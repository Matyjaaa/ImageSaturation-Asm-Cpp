# Zmiana Nasycenia Obrazu (C++ vs x64 Assembly)

## Opis Projektu
Projekt to aplikacja okienkowa (Visual Studio) umożliwiająca modyfikację nasycenia kolorów w obrazach cyfrowych (formaty BMP, JPG, PNG). Głównym celem projektu było zaimplementowanie algorytmu przetwarzania obrazu w języku niskopoziomowym (Asembler x64) z wykorzystaniem instrukcji wektorowych i porównanie jego wydajności z implementacją w C++.

## Algorytm
Algorytm modyfikacji nasycenia opiera się na uproszczonym modelu barw HSV. 
1. Dla każdego piksela wyznaczana jest składowa jasności (Value) jako maksimum z wartości kanałów RGB.
2. Nasycenie jest modyfikowane poprzez zmianę różnicy między wartością poszczególnych kanałów a wyznaczoną jasnością.

## Technologie i Architektura
* **Interfejs Użytkownika:** Aplikacja okienkowa pozwalająca na wybór biblioteki (C++ lub ASM), wczytanie obrazu, zapis wyniku oraz podgląd czasu wykonania.
* **Wielowątkowość:** Możliwość podziału pracy od 1 do 64 wątków w celu analizy skalowalności.
* **Asembler x64:** Wykorzystanie instrukcji wektorowych (SSE) takich jak `maxss`, `subss`, `mulss`, `addss` na rejestrach `XMM` do równoległych obliczeń na liczbach zmiennoprzecinkowych.