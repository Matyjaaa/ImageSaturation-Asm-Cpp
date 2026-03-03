; Temat projektu:   Zmiana nasycenia kolorów
; Plik:             SaturationAsm.asm
; Opis algorytmu:   Biblioteka realizuje zmianê nasycenia kolorów w modelu RGB.
;                   Dla ka¿dego piksela obliczana jest jasnoœæ V = max(R,G,B).
;                   Nastêpnie ka¿da sk³adowa jest przeliczana wg wzoru:
;                   Nowy = V + (Stary - V) * Wspó³czynnik.
;                   Operacje wykonywane s¹ na rejestrach wektorowych XMM (SSE).

option casemap:none

PUBLIC DllMain
PUBLIC _DllMainCRTStartup
PUBLIC ChangeSaturation

.data
    valMin REAL4 0.0      ; Dolna granica dla wartoœci koloru (0.0)
    valMax REAL4 255.0    ; Górna granica dla wartoœci koloru (255.0)

.code



; Procedura:    _DllMainCRTStartup / DllMain
; Opis:         Punkt wejœcia do biblioteki dynamicznej (DLL).
;               Wymagany przez linker MSVC w projektach bez bibliotek standardowych.
; Parametry:    Brak istotnych dla logiki algorytmu.
; Zwraca:       RAX = 1 (TRUE) - inicjalizacja powiod³a siê.

_DllMainCRTStartup PROC
    jmp DllMain
_DllMainCRTStartup ENDP

DllMain PROC
    mov rax, 1
    ret
DllMain ENDP

; Procedura:    ChangeSaturation
; Opis:         G³ówna procedura przetwarzaj¹ca obraz. Przechodzi przez wszystkie piksele,
;               oblicza sk³adow¹ Value i modyfikuje nasycenie.
;
; Parametry wejœciowe:
;   RCX (wskaŸnik) - Adres bufora z danymi obrazu (uint8_t* pixels).
;   EDX (int)      - Szerokoœæ obrazu w pikselach (width).
;   R8D (int)      - Liczba wierszy do przetworzenia (height) - wspiera wielow¹tkowoœæ.
;   R9D (int)      - Stride (szerokoœæ wiersza w bajtach ³¹cznie z paddingiem).
;   [RSP+40]       - (float) Wspó³czynnik nasycenia (saturationFactor) przekazany przez stos.

ChangeSaturation PROC

    ; Zabezpieczenie rejestrów
    push r12            ; Zapisz R12 na stosie (u¿ywany jako bufor koloru)
    push r13            ; Zapisz R13 na stosie (u¿ywany jako licznik X)
    
    ; Pobranie saturationFactor ze stosu
    ; RSP + 8 (ret) + 16 (2x push) + 32 (shadow) = RSP + 56 (38h)
    movss xmm5, dword ptr [rsp + 38h] 

    xor r10, r10        ; Wyzerowanie licznika wierszy (Y = 0)

LoopY:
    cmp r10d, r8d       ; if Y >= Height -> koniec
    jge EndProc

    mov r11, rcx        ; R11 = wskaŸnik piksela
    xor r13, r13        ; Wyzerowanie licznika kolumn (X = 0)

LoopX:
    cmp r13d, edx       ; if X >= Width -> nastêpny wiersz
    jge NextRow

    ; --- 1. Wczytanie BGR / RGB do XMM ---
    movzx r12d, byte ptr [r11]      ; Wczytanie sk³adowej 1 (np. Blue) do rejestru ogólnego
    cvtsi2ss xmm0, r12d             ; Konwersja liczby ca³kowitej na float (Single Precision) -> XMM0
    
    movzx r12d, byte ptr [r11+1]    ; Wczytanie sk³adowej 2 (np. Green)
    cvtsi2ss xmm1, r12d             ; Konwersja na float -> XMM1

    movzx r12d, byte ptr [r11+2]    ; Wczytanie sk³adowej 3 (np. Red)
    cvtsi2ss xmm2, r12d             ; Konwersja na float -> XMM2

    ; --- 2. Obliczenie Value (V) ---
    movaps xmm3, xmm0               ; Kopiuj sk³adow¹ 1 do XMM3
    maxss xmm3, xmm1                ; XMM3 = max(XMM3, Sk³adowa2)
    maxss xmm3, xmm2                ; XMM3 = max(XMM3, Sk³adowa3) -> XMM3 zawiera teraz Value (V)

    ; --- 3. Obliczenie nowego koloru (Dla kana³u 1 - przyk³ad) ---
    ; Wzór: Wynik = V + (Stary - V) * Factor
    subss xmm0, xmm3                ; XMM0 = Stary - V (Ró¿nica od jasnoœci)
    mulss xmm0, xmm5                ; XMM0 = Ró¿nica * Factor (Skalowanie nasycenia)
    addss xmm0, xmm3                ; XMM0 = V + Wynik (Nowa wartoœæ koloru)
    
    call ClampAndStore              ; Wywo³anie procedury zabezpieczaj¹cej zakres [0-255]
    mov byte ptr [r11], al          ; Zapisanie przetworzonego bajtu z powrotem do pamiêci

    ; >>> Kana³ 2 <<<
    subss xmm1, xmm3    ; Diff = G - V
    mulss xmm1, xmm5
    addss xmm1, xmm3
    movaps xmm0, xmm1   ; Przenieœ do XMM0 dla funkcji Clamp
    call ClampAndStore
    mov byte ptr [r11+1], al

    ; >>> Kana³ 3 <<<
    subss xmm2, xmm3    ; Diff = B - V
    mulss xmm2, xmm5
    addss xmm2, xmm3
    movaps xmm0, xmm2
    call ClampAndStore
    mov byte ptr [r11+2], al

    ; --- Nastêpny piksel ---
    add r11, 3
    inc r13
    jmp LoopX

NextRow:
    add rcx, r9         ; Skok o stride
    inc r10
    jmp LoopY

EndProc:
    pop r13
    pop r12
    ret

; --- Funkcja pomocnicza: Clamp ---
ClampAndStore:
    minss xmm0, valMax
    maxss xmm0, valMin
    cvtss2si eax, xmm0
    ret

ChangeSaturation ENDP
END