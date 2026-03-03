/*
Temat projektu:     Zmiana nasycenia kolorów
Plik:               SaturationCpp.cpp
Opis algorytmu:     Biblioteka referencyjna napisana w C++. Implementuje ten sam algorytm
                    co wersja asemblerowa: modyfikacjê nasycenia poprzez manipulacjê
                    ró¿nic¹ wartoœci piksela od jego jasnoœci (Value).
                    S³u¿y do porównania wydajnoœci oraz weryfikacji poprawnoœci ASM.
*/


#include <cstdint>


// Funkcja:      clamp_u8
// Opis:         Funkcja pomocnicza typu inline. Zabezpiecza wartoœæ zmiennoprzecinkow¹
//               przed wyjœciem poza zakres 8-bitowy (0-255) i rzutuje na uint8_t.
//
// Parametry wejœciowe:
//   v (float) - Wartoœæ obliczona, mog¹ca wykraczaæ poza zakres [0, 255].
//
// Zwraca:
//   uint8_t   - Wartoœæ przyciêta do zakresu [0, 255]

static inline uint8_t clamp_u8(float v)
{
    if (v < 0.0f)   return 0;
    if (v > 255.0f) return 255;
    return (uint8_t)v;
}

// Funkcja:      ChangeSaturation
// Opis:         G³ówna funkcja eksportowana z DLL. Przetwarza obraz piksel po pikselu.
//
// Parametry wejœciowe:
//   pixels (uint8_t*)     - WskaŸnik do pierwszego bajtu danych obrazu.
//   width (int)           - Szerokoœæ obrazu.
//   height (int)          - Wysokoœæ fragmentu obrazu przydzielonego do przetworzenia.
//   stride (int)          - Rzeczywista szerokoœæ wiersza w pamiêci (z paddingiem).
//   saturationFactor (float) - Mno¿nik nasycenia (0.0 = skala szaroœci, 1.0 = orygina³).
//
// Parametry wyjœciowe:
//   Brak. Dane s¹ modyfikowane bezpoœrednio w buforze `pixels`.

extern "C" __declspec(dllexport)
void ChangeSaturation(
    uint8_t* __restrict pixels,
    int width,
    int height,
    int stride,
    float saturationFactor)
{
    // Pêtla po wierszach obrazu
    for (int y = 0; y < height; ++y)
    {
        // Obliczenie wskaŸnika na pocz¹tek bie¿¹cego wiersza
        uint8_t* row = pixels + y * stride;

        // Pêtla po kolumnach (pikselach) w wierszu
        for (int x = 0; x < width; ++x)
        {
            // WskaŸnik na konkretny piksel (3 bajty: R, G, B)
            uint8_t* p = row + x * 3;

            // 1. Konwersja bajtów na float dla precyzji obliczeñ
            float r = (float)p[0];
            float g = (float)p[1];
            float b = (float)p[2];

            // 2. Wyznaczenie Value (V) wg modelu HSV: V = max(R, G, B)
            float v = r > g ? r : g;
            v = v > b ? v : b;

            // 3. Zastosowanie wzoru na zmianê nasycenia
            // NewColor = V + (OldColor - V) * Saturation
            r = v + (r - v) * saturationFactor;
            g = v + (g - v) * saturationFactor;
            b = v + (b - v) * saturationFactor;

            // 4. Zabezpieczenie zakresu (Clamp) i zapis z powrotem do pamiêci
            p[0] = clamp_u8(r);
            p[1] = clamp_u8(g);
            p[2] = clamp_u8(b);
        }
    }
}
