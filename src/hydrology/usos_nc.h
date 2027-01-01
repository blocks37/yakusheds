// YakuSheds · Número de curva por uso del suelo y grupo hidrológico, humedad media (AMC II).
// Fuente: USDA-SCS (1986), Urban Hydrology for Small Watersheds, TR-55, 2.ª ed., tablas 2-2a a 2-2d. 0 = sin valor.
#pragma once
namespace ys {
struct UsoNC {
  const char *grupo, *uso;
  int nc[4];  // grupos A, B, C y D
};
inline constexpr UsoNC USOS_NC[] = {
    {"Pastos y matorral", "Pastizal, mala condición (cobertura menor de 50 %)", {68, 79, 86, 89}},
    {"Pastos y matorral", "Pastizal, condición regular (50 a 75 %)", {49, 69, 79, 84}},
    {"Pastos y matorral", "Pastizal, buena condición (mayor de 75 %)", {39, 61, 74, 80}},
    {"Pastos y matorral", "Pradera sin pastoreo", {30, 58, 71, 78}},
    {"Pastos y matorral", "Matorral, mala condición", {48, 67, 77, 83}},
    {"Pastos y matorral", "Matorral, condición regular", {35, 56, 70, 77}},
    {"Pastos y matorral", "Matorral, buena condición", {30, 48, 65, 73}},
    {"Bosque", "Bosque, mala condición", {45, 66, 77, 83}},
    {"Bosque", "Bosque, condición regular", {36, 60, 73, 79}},
    {"Bosque", "Bosque, buena condición", {30, 55, 70, 77}},
    {"Zonas áridas y semiáridas", "Herbazal con matorral ralo, mala condición", {0, 80, 87, 93}},
    {"Zonas áridas y semiáridas", "Herbazal con matorral ralo, condición regular", {0, 71, 81, 89}},
    {"Zonas áridas y semiáridas", "Herbazal con matorral ralo, buena condición", {0, 62, 74, 85}},
    {"Zonas áridas y semiáridas", "Matorral desértico, mala condición", {63, 77, 85, 88}},
    {"Zonas áridas y semiáridas", "Matorral desértico, condición regular", {55, 72, 81, 86}},
    {"Zonas áridas y semiáridas", "Matorral desértico, buena condición", {49, 68, 79, 84}},
    {"Cultivos", "Barbecho, suelo desnudo", {77, 86, 91, 94}},
    {"Cultivos", "Cultivo en surcos rectos, mala condición", {72, 81, 88, 91}},
    {"Cultivos", "Cultivo en surcos rectos, buena condición", {67, 78, 85, 89}},
    {"Cultivos", "Cultivo en surcos a nivel, buena condición", {65, 75, 82, 86}},
    {"Cultivos", "Cultivo en surcos a nivel con andenes o terrazas, buena condición", {62, 71, 78, 81}},
    {"Cultivos", "Cereales en surcos rectos, mala condición", {65, 76, 84, 88}},
    {"Cultivos", "Cereales en surcos rectos, buena condición", {63, 75, 83, 87}},
    {"Urbano y otros", "Techos, pavimento y otras superficies impermeables", {98, 98, 98, 98}},
    {"Urbano y otros", "Camino de grava", {76, 85, 89, 91}},
    {"Urbano y otros", "Camino de tierra", {72, 82, 87, 89}},
    {"Urbano y otros", "Zona comercial (85 % impermeable)", {89, 92, 94, 95}},
    {"Urbano y otros", "Zona industrial (72 % impermeable)", {81, 88, 91, 93}},
    {"Urbano y otros", "Vivienda, lotes de 500 m² o menos (65 % impermeable)", {77, 85, 90, 92}},
    {"Urbano y otros", "Vivienda, lotes de 1000 m² (38 % impermeable)", {61, 75, 83, 87}},
    {"Urbano y otros", "Vivienda, lotes de 2000 m² (25 % impermeable)", {54, 70, 80, 85}},
    {"Urbano y otros", "Terreno recién removido, sin vegetación", {77, 86, 91, 94}}};
}  // namespace ys
