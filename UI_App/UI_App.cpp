/*
Temat projektu:     Zmiana nasycenia kolorów
Plik:               UI_App.cpp
Opis algorytmu:     Główna aplikacja okienkowa (GUI) realizująca interfejs użytkownika.
                    Odpowiada za:
                    - Wczytywanie i zapisywanie plików graficznych (GDI+).
                    - Wyświetlanie podglądu "Przed" i "Po".
                    - Zarządzanie wątkami (std::thread) dla zrównoleglenia obliczeń.
                    - Dynamiczne ładowanie bibliotek DLL (ASM/C++) i pomiar czasu.
*/

// Wymuszenie stylu wizualnego Windows
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

#define NOMINMAX 

#include "framework.h"
#include "UI_App.h"
#include <commdlg.h>  
#include <commctrl.h> 
#include <string>
#include <vector>
#include <stdio.h>
#include <fstream> 
#include <algorithm> 
#include <thread> 

#include <objidl.h>
#include <gdiplus.h>

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "comctl32.lib")

using namespace Gdiplus;

#define MAX_LOADSTRING 100

// --- ID KONTROLEK ---
#define ID_BTN_LOAD      1001
#define ID_BTN_PROCESS   1002
#define ID_RB_CPP        1003
#define ID_RB_ASM        1004
#define ID_SLIDER_SAT    1005
#define ID_LABEL_TIME    1006
#define ID_LABEL_SAT_VAL 1007
#define ID_BTN_SAVE      1009
#define ID_SLIDER_THREAD 1010 
#define ID_LABEL_THR_VAL 1011
#define ID_GROUP_LIB     1012

// Zmienne globalne
HINSTANCE hInst;                                // Uchwyt instancji aplikacji
WCHAR szTitle[MAX_LOADSTRING];                  // Tytuł paska tytułu
WCHAR szWindowClass[MAX_LOADSTRING];            // Nazwa klasy okna głównego

// Uchwyty do kontrolek GUI
HWND hBtnLoad, hBtnSave, hBtnProcess, hRbCpp, hRbAsm, hSliderSat, hLabelTime;
HWND hLabelSatVal, hSliderThread, hLabelThreadVal, hGroupLib;
HFONT hFontNormal, hFontBold;                   // Czcionki interfejsu
HBRUSH hBrushBg;                                // Pędzel tła

// Zmienne graficzne
HBITMAP hBitmapOriginal = NULL;                 // Oryginalny obraz (tylko do odczytu)
HBITMAP hBitmapProcessed = NULL;                // Obraz po przetworzeniu (do wyświetlania)
int imgWidth = 0, imgHeight = 0;                // Wymiary obrazu
std::vector<uint8_t> imgData;                   // Bufor z surowymi bajtami pikseli (RGB)

ULONG_PTR gdiplusToken;

// Definicja typu funkcji eksportowanej z DLL
typedef void(*ChangeSaturationFunc)(uint8_t*, int, int, int, float);

// Deklaracje funkcji lokalnych
ATOM MyRegisterClass(HINSTANCE hInstance);
BOOL InitInstance(HINSTANCE, int);
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void ProcessImage(HWND hWnd);
bool LoadImageFile(HWND hWnd);
bool SaveImageFile(HWND hWnd);
int GetEncoderClsid(const WCHAR* format, CLSID* pClsid);
void CreateModernFonts();

// Procedura:    wWinMain
// Opis:         Główny punkt wejścia aplikacji Win32. Inicjalizuje GDI+, tworzy okno
//               i uruchamia pętlę komunikatów.

int APIENTRY wWinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrev, _In_ LPWSTR lpCmdLine, _In_ int nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrev);
    UNREFERENCED_PARAMETER(lpCmdLine);

    // Inicjalizacja biblioteki GDI+
    GdiplusStartupInput gdiplusStartupInput;
    GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);

    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_UIAPP, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    if (!InitInstance(hInstance, nCmdShow)) return FALSE;

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    GdiplusShutdown(gdiplusToken);
    return (int)msg.wParam;
}

// Procedura:    MyRegisterClass
// Opis:         Rejestruje klasę okna, ustawia ikonę, kursor i kolor tła.

ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;
    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_UIAPP));
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);

    // Ustawienie jasnoszarego tła dla okna
    hBrushBg = CreateSolidBrush(RGB(242, 242, 242));
    wcex.hbrBackground = hBrushBg;

    wcex.lpszMenuName = MAKEINTRESOURCEW(IDC_UIAPP);
    wcex.lpszClassName = szWindowClass;
    wcex.hIconSm = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));
    return RegisterClassExW(&wcex);
}

// Procedura:    InitInstance
// Opis:         Tworzy i wyświetla główne okno aplikacji.

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
    hInst = hInstance;
    HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, 0, 1200, 900, nullptr, nullptr, hInstance, nullptr);

    if (!hWnd) return FALSE;
    CreateModernFonts();
    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);
    return TRUE;
}

void CreateModernFonts() {
    hFontNormal = CreateFont(19, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    hFontBold = CreateFont(19, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
}

// Procedura:    WndProc
// Opis:         Główna procedura obsługi komunikatów okna. Reaguje na kliknięcia,
//               rysowanie (WM_PAINT), zmiany suwaków itp.

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
    {
        // KOLUMNA 1: PLIKI I BIBLIOTEKA
        hBtnLoad = CreateWindow(L"BUTTON", L"Wczytaj Obraz", WS_CHILD | WS_VISIBLE,
            20, 20, 160, 35, hWnd, (HMENU)ID_BTN_LOAD, hInst, NULL);
        SendMessage(hBtnLoad, WM_SETFONT, (WPARAM)hFontBold, TRUE);

        hGroupLib = CreateWindow(L"BUTTON", L"Biblioteka:", WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
            20, 70, 160, 90, hWnd, (HMENU)ID_GROUP_LIB, hInst, NULL);
        SendMessage(hGroupLib, WM_SETFONT, (WPARAM)hFontNormal, TRUE);

        hRbCpp = CreateWindow(L"BUTTON", L"C++", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON,
            30, 95, 140, 25, hWnd, (HMENU)ID_RB_CPP, hInst, NULL);
        SendMessage(hRbCpp, WM_SETFONT, (WPARAM)hFontNormal, TRUE);

        hRbAsm = CreateWindow(L"BUTTON", L"ASM", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON,
            30, 125, 140, 25, hWnd, (HMENU)ID_RB_ASM, hInst, NULL);
        SendMessage(hRbAsm, WM_SETFONT, (WPARAM)hFontNormal, TRUE);
        SendMessage(hRbCpp, BM_SETCHECK, BST_CHECKED, 0);


        // KOLUMNA 2: PARAMETRY

        // 1. Nasycenie
        HWND hLabelSat = CreateWindow(L"STATIC", L"Nasycenie Kolorów (0.0 - 10.0):", WS_CHILD | WS_VISIBLE,
            220, 20, 250, 20, hWnd, NULL, hInst, NULL);
        SendMessage(hLabelSat, WM_SETFONT, (WPARAM)hFontNormal, TRUE);

        // Suwak (0-1000)
        hSliderSat = CreateWindow(TRACKBAR_CLASS, L"", WS_CHILD | WS_VISIBLE | TBS_NOTICKS | TBS_ENABLESELRANGE,
            220, 45, 300, 30, hWnd, (HMENU)ID_SLIDER_SAT, hInst, NULL);
        SendMessage(hSliderSat, TBM_SETRANGE, TRUE, MAKELPARAM(0, 1000));
        SendMessage(hSliderSat, TBM_SETPOS, TRUE, 100);

        // Etykieta wartości
        hLabelSatVal = CreateWindow(L"STATIC", L"1.00 x", WS_CHILD | WS_VISIBLE,
            530, 45, 60, 25, hWnd, (HMENU)ID_LABEL_SAT_VAL, hInst, NULL);
        SendMessage(hLabelSatVal, WM_SETFONT, (WPARAM)hFontBold, TRUE);

        // 2. Wątki
        HWND hLabelTh = CreateWindow(L"STATIC", L"Wielowątkowość (1 - 64 rdzenie):", WS_CHILD | WS_VISIBLE,
            220, 85, 250, 20, hWnd, NULL, hInst, NULL);
        SendMessage(hLabelTh, WM_SETFONT, (WPARAM)hFontNormal, TRUE);

        // Suwak (1-64)
        hSliderThread = CreateWindow(TRACKBAR_CLASS, L"", WS_CHILD | WS_VISIBLE | TBS_NOTICKS,
            220, 110, 300, 30, hWnd, (HMENU)ID_SLIDER_THREAD, hInst, NULL);
        SendMessage(hSliderThread, TBM_SETRANGE, TRUE, MAKELPARAM(1, 64));

        // Wykrycie liczby rdzeni
        int defaultThreads = std::thread::hardware_concurrency();
        if (defaultThreads < 1) defaultThreads = 4;
        SendMessage(hSliderThread, TBM_SETPOS, TRUE, defaultThreads);

        // Etykieta wartości
        hLabelThreadVal = CreateWindow(L"STATIC", L"4", WS_CHILD | WS_VISIBLE,
            530, 110, 50, 25, hWnd, (HMENU)ID_LABEL_THR_VAL, hInst, NULL);
        SendMessage(hLabelThreadVal, WM_SETFONT, (WPARAM)hFontBold, TRUE);

        wchar_t thBuf[10];
        swprintf_s(thBuf, L"%d", defaultThreads);
        SetWindowText(hLabelThreadVal, thBuf);


        // KOLUMNA 3: AKCJE
        hBtnProcess = CreateWindow(L"BUTTON", L"PRZETWÓRZ OBRAZ", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
            650, 20, 200, 50, hWnd, (HMENU)ID_BTN_PROCESS, hInst, NULL);
        SendMessage(hBtnProcess, WM_SETFONT, (WPARAM)hFontBold, TRUE);

        hBtnSave = CreateWindow(L"BUTTON", L"Zapisz Wynik", WS_CHILD | WS_VISIBLE,
            650, 80, 200, 35, hWnd, (HMENU)ID_BTN_SAVE, hInst, NULL);
        SendMessage(hBtnSave, WM_SETFONT, (WPARAM)hFontNormal, TRUE);
        EnableWindow(hBtnSave, FALSE);

        hLabelTime = CreateWindow(L"STATIC", L"Czas wykonania: --- ms", WS_CHILD | WS_VISIBLE,
            650, 125, 250, 25, hWnd, (HMENU)ID_LABEL_TIME, hInst, NULL);
        SendMessage(hLabelTime, WM_SETFONT, (WPARAM)hFontBold, TRUE);
    }
    break;

    // Obsługa kolorowania kontrolek
    case WM_CTLCOLORSTATIC:
    {
        HDC hdcStatic = (HDC)wParam;
        SetBkMode(hdcStatic, TRANSPARENT);
        SetTextColor(hdcStatic, RGB(40, 40, 40));
        return (LRESULT)hBrushBg;
    }
    break;

    case WM_CTLCOLORBTN:
        return (LRESULT)hBrushBg;

    // Obsługa zdarzeń z suwaków
    case WM_HSCROLL:
        if ((HWND)lParam == hSliderSat) {
            int pos = SendMessage(hSliderSat, TBM_GETPOS, 0, 0);
            wchar_t buf[20];
            swprintf_s(buf, L"%.2f x", pos / 100.0f);
            SetWindowText(hLabelSatVal, buf);
        }
        else if ((HWND)lParam == hSliderThread) {
            int th = SendMessage(hSliderThread, TBM_GETPOS, 0, 0);
            wchar_t buf[20];
            swprintf_s(buf, L"%d", th);
            SetWindowText(hLabelThreadVal, buf);
        }
        break;

    // Obsługa kliknięć przycisków
    case WM_COMMAND:
        if (LOWORD(wParam) == ID_BTN_LOAD) {
            if (LoadImageFile(hWnd)) { InvalidateRect(hWnd, NULL, TRUE); EnableWindow(hBtnSave, TRUE); }
        }
        else if (LOWORD(wParam) == ID_BTN_PROCESS) { ProcessImage(hWnd); }
        else if (LOWORD(wParam) == ID_BTN_SAVE) { SaveImageFile(hWnd); }
        break;

    // Rysowanie interfejsu
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        RECT rcClient;
        GetClientRect(hWnd, &rcClient);

        // Wysokość panelu sterowania
        int topBarHeight = 180;
        RECT rcImages = { 0, topBarHeight, rcClient.right, rcClient.bottom };

        // Ciemne tło dla zdjęć
        HBRUSH hDarkBrush = CreateSolidBrush(RGB(50, 50, 50));
        FillRect(hdc, &rcImages, hDarkBrush);
        DeleteObject(hDarkBrush);

        // Linia oddzielająca
        HPEN hPenSeparator = CreatePen(PS_SOLID, 1, RGB(200, 200, 200));
        HGDIOBJ oldPen = SelectObject(hdc, hPenSeparator);
        MoveToEx(hdc, 0, topBarHeight, NULL);
        LineTo(hdc, rcClient.right, topBarHeight);
        SelectObject(hdc, oldPen);
        DeleteObject(hPenSeparator);

        // Wyświetlanie obrazów (jeśli są załadowane)
        if (hBitmapOriginal && hBitmapProcessed)
        {
            // Logika skalowania i centrowania dwóch obrazów obok siebie
            int margin = 20;
            int spacing = 10;
            int availW = rcClient.right - (2 * margin) - spacing;
            int availH = (rcClient.bottom - topBarHeight) - (2 * margin);

            if (availW > 0 && availH > 0)
            {
                int singleW = availW / 2;

                HDC hMemDC = CreateCompatibleDC(hdc);
                SetStretchBltMode(hdc, HALFTONE);
                SetBrushOrgEx(hdc, 0, 0, NULL);

                float ratio = std::min((float)singleW / imgWidth, (float)availH / imgHeight);
                int drawW = (int)(imgWidth * ratio);
                int drawH = (int)(imgHeight * ratio);

                // Rysowanie Lewej Strony (Oryginał)
                int lx = margin + (singleW - drawW) / 2;
                int ly = topBarHeight + margin + (availH - drawH) / 2;

                SetBkMode(hdc, TRANSPARENT);
                SetTextColor(hdc, RGB(200, 200, 200));
                SelectObject(hdc, hFontBold);
                TextOut(hdc, lx, ly - 25, L"ORYGINAŁ", 8);

                HBITMAP hOld = (HBITMAP)SelectObject(hMemDC, hBitmapOriginal);
                StretchBlt(hdc, lx, ly, drawW, drawH, hMemDC, 0, 0, imgWidth, imgHeight, SRCCOPY);

                // Ramka
                HBRUSH hFrame = CreateSolidBrush(RGB(255, 255, 255));
                RECT frL = { lx - 2, ly - 2, lx + drawW + 2, ly + drawH + 2 };
                FrameRect(hdc, &frL, hFrame);

                // Rysowanie Prawej Strony (Wynik)
                int rx = margin + singleW + spacing + (singleW - drawW) / 2;
                TextOut(hdc, rx, ly - 25, L"WYNIK (EDYCJA)", 14);

                SelectObject(hMemDC, hBitmapProcessed);
                StretchBlt(hdc, rx, ly, drawW, drawH, hMemDC, 0, 0, imgWidth, imgHeight, SRCCOPY);

                RECT frR = { rx - 2, ly - 2, rx + drawW + 2, ly + drawH + 2 };
                FrameRect(hdc, &frR, hFrame);

                DeleteObject(hFrame);
                SelectObject(hMemDC, hOld);
                DeleteDC(hMemDC);
            }
        }
        else
        {
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(100, 100, 100));
            SelectObject(hdc, hFontBold);
            const wchar_t* msg = L"Wczytaj obraz, aby rozpocząć edycję...";
            TextOut(hdc, rcClient.right / 2 - 150, topBarHeight + 100, msg, wcslen(msg));
        }

        EndPaint(hWnd, &ps);
    }
    break;

    case WM_SIZE:
        InvalidateRect(hWnd, NULL, TRUE);
        break;

    case WM_DESTROY:
        if (hBitmapOriginal) DeleteObject(hBitmapOriginal);
        if (hBitmapProcessed) DeleteObject(hBitmapProcessed);
        if (hFontNormal) DeleteObject(hFontNormal);
        if (hFontBold) DeleteObject(hFontBold);
        if (hBrushBg) DeleteObject(hBrushBg);
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

// Procedura:    LoadImageFile
// Opis:         Otwiera okno dialogowe wyboru pliku i wczytuje obraz przy użyciu GDI+.
//               Konwertuje obraz do formatu HBITMAP (DIB Section).

bool LoadImageFile(HWND hWnd) {
    OPENFILENAME ofn;
    wchar_t szFile[260] = { 0 };

    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hWnd;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);

    ofn.lpstrFilter = L"Obrazy (*.jpg, *.png, *.bmp)\0*.jpg;*.jpeg;*.png;*.bmp\0\0"; 
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

    if (GetOpenFileName(&ofn)) {
        Bitmap* pBitmap = Bitmap::FromFile(ofn.lpstrFile);
        if (!pBitmap || pBitmap->GetLastStatus() != Ok) { delete pBitmap; return false; }
        HBITMAP hNew; Color bg(255, 255, 255); pBitmap->GetHBITMAP(bg, &hNew); delete pBitmap;
        if (hBitmapOriginal) DeleteObject(hBitmapOriginal);
        if (hBitmapProcessed) DeleteObject(hBitmapProcessed);
        hBitmapOriginal = hNew;
        hBitmapProcessed = (HBITMAP)CopyImage(hBitmapOriginal, IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION);
        BITMAP bm; GetObject(hBitmapOriginal, sizeof(bm), &bm);
        imgWidth = bm.bmWidth; imgHeight = bm.bmHeight;
        imgData.clear();
        return true;
    }
    return false;
}

// Funkcja pomocnicza do pobierania kodera obrazu (JPG/PNG) dla GDI+
int GetEncoderClsid(const WCHAR* format, CLSID* pClsid) {
    UINT num = 0, size = 0; GetImageEncodersSize(&num, &size);
    if (size == 0) return -1;
    ImageCodecInfo* pImageCodecInfo = (ImageCodecInfo*)(malloc(size));
    GetImageEncoders(num, size, pImageCodecInfo);
    for (UINT j = 0; j < num; ++j) {
        if (wcscmp(pImageCodecInfo[j].MimeType, format) == 0) {
            *pClsid = pImageCodecInfo[j].Clsid; free(pImageCodecInfo); return j;
        }
    }
    free(pImageCodecInfo); return -1;
}

// Procedura:    SaveImageFile
// Opis:         Zapisuje przetworzony obraz do pliku (JPG/PNG/BMP).

bool SaveImageFile(HWND hWnd) {
    if (!hBitmapProcessed) return false;

    OPENFILENAME ofn;
    wchar_t szFile[260] = L"wynik";

    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hWnd;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);

    // Filtry: 1=JPG, 2=PNG, 3=BMP
    ofn.lpstrFilter = L"Obraz JPEG (*.jpg)\0*.jpg\0Obraz PNG (*.png)\0*.png\0Mapa bitowa (*.bmp)\0*.bmp\0\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT;

    if (GetSaveFileName(&ofn)) {
        std::wstring wsFile(szFile);

        // Konwersja na małe litery dla łatwiejszego sprawdzania
        std::wstring wsCheck = wsFile;
        std::transform(wsCheck.begin(), wsCheck.end(), wsCheck.begin(), ::tolower);

        CLSID encoderClsid;
        bool formatSelected = false;

        // KROK 1: Sprawdzenie, co użytkownik wpisał ręcznie

        // Czy wpisał .png?
        if (wsCheck.length() >= 4 && wsCheck.substr(wsCheck.length() - 4) == L".png") {
            GetEncoderClsid(L"image/png", &encoderClsid);
            formatSelected = true;
        }
        // Czy wpisał .bmp?
        else if (wsCheck.length() >= 4 && wsCheck.substr(wsCheck.length() - 4) == L".bmp") {
            GetEncoderClsid(L"image/bmp", &encoderClsid);
            formatSelected = true;
        }
        // Czy wpisał .jpg lub .jpeg?
        else if ((wsCheck.length() >= 4 && wsCheck.substr(wsCheck.length() - 4) == L".jpg") ||
            (wsCheck.length() >= 5 && wsCheck.substr(wsCheck.length() - 5) == L".jpeg")) {
            GetEncoderClsid(L"image/jpeg", &encoderClsid);
            formatSelected = true;
        }

        // KROK 2: Jeśli nie wpisał rozszerzenia, użyj wyboru z listy
        if (!formatSelected) {
            if (ofn.nFilterIndex == 2) { // Wybrano PNG z listy
                wsFile += L".png";
                GetEncoderClsid(L"image/png", &encoderClsid);
            }
            else if (ofn.nFilterIndex == 3) { // Wybrano BMP z listy
                wsFile += L".bmp";
                GetEncoderClsid(L"image/bmp", &encoderClsid);
            }
            else { // Domyślnie lub wybrano JPEG
                wsFile += L".jpg";
                GetEncoderClsid(L"image/jpeg", &encoderClsid);
            }
        }

        // Zapis
        Bitmap bmp(hBitmapProcessed, NULL);
        Status stat = bmp.Save(wsFile.c_str(), &encoderClsid, NULL);

        if (stat == Ok) return true;
    }
    return false;
}

// Procedura:    ProcessImage
// Opis:         Kluczowa funkcja sterująca przetwarzaniem.
//               1. Pobiera parametry z GUI.
//               2. Ładuje odpowiednią DLL (ASM lub C++).
//               3. Dzieli obraz na pasy i uruchamia wątki.
//               4. Mierzy czas i aktualizuje wynik na ekranie.

void ProcessImage(HWND hWnd) {
    if (!hBitmapOriginal) { MessageBox(hWnd, L"Wczytaj obraz!", L"Info", MB_OK); return; }

    bool useAsm = (SendMessage(hRbAsm, BM_GETCHECK, 0, 0) == BST_CHECKED);
    float saturation = SendMessage(hSliderSat, TBM_GETPOS, 0, 0) / 100.0f;
    int threadsN = (int)SendMessage(hSliderThread, TBM_GETPOS, 0, 0);

    // Zabezpieczenie zakresu wątków
    if (threadsN < 1) threadsN = 1;
    if (threadsN > 64) threadsN = 64;

    BITMAP bm; GetObject(hBitmapOriginal, sizeof(bm), &bm);
    int stride = ((bm.bmWidth * bm.bmBitsPixel + 31) / 32) * 4;
    imgData.resize(stride * bm.bmHeight);

    HDC hdc = GetDC(hWnd);
    BITMAPINFO bmi = { 0 }; bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = bm.bmWidth; bmi.bmiHeader.biHeight = -bm.bmHeight;
    bmi.bmiHeader.biPlanes = 1; bmi.bmiHeader.biBitCount = 24; bmi.bmiHeader.biCompression = BI_RGB;
    GetDIBits(hdc, hBitmapOriginal, 0, bm.bmHeight, imgData.data(), &bmi, DIB_RGB_COLORS);

    // Dynamiczne ładowanie biblioteki DLL
    HMODULE hLib = LoadLibrary(useAsm ? L"SaturationAsm.dll" : L"SaturationCpp.dll");
    if (!hLib) { ReleaseDC(hWnd, hdc); return; }
    ChangeSaturationFunc proc = (ChangeSaturationFunc)GetProcAddress(hLib, "ChangeSaturation");

    // Pomiar czasu (Start)
    LARGE_INTEGER freq, start, end;
    QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&start);

    // Uruchomienie wątków
    std::vector<std::thread> ths;
    int rowsPerTh = bm.bmHeight / threadsN;
    int rem = bm.bmHeight % threadsN;
    int currY = 0;

    for (int i = 0; i < threadsN; i++) {
        int r = rowsPerTh + (i == threadsN - 1 ? rem : 0);
        ths.emplace_back(proc, imgData.data() + (currY * stride), bm.bmWidth, r, stride, saturation);
        currY += r;
    }
    // Oczekiwanie na zakończenie wątków
    for (auto& t : ths) t.join();

    // Pomiar czasu (Stop)
    QueryPerformanceCounter(&end);
    FreeLibrary(hLib);

    // Wyświetlenie wyniku czasowego
    double ms = (double)(end.QuadPart - start.QuadPart) * 1000.0 / freq.QuadPart;
    wchar_t buf[100];
    swprintf_s(buf, L"Czas (%d w., %s): %.3f ms",
        threadsN,
        useAsm ? L"ASM" : L"C++",
        ms);

    SetWindowText(hLabelTime, buf);

    SetDIBits(hdc, hBitmapProcessed, 0, bm.bmHeight, imgData.data(), &bmi, DIB_RGB_COLORS);
    ReleaseDC(hWnd, hdc);
    InvalidateRect(hWnd, NULL, TRUE);
    EnableWindow(hBtnSave, TRUE);
}