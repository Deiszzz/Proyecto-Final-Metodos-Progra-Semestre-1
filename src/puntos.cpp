#include "puntos.hpp"

#include <algorithm>
#include <cmath>

using namespace std;

int calculadora_puntos(const Funcion& funcion, int ataque_inicial) {
    int64_t suma_ataques = 0;

    for (int turno = 0; turno < ANALISIS_PUNTAJE; ++turno) {
        suma_ataques += funcion.ataque(ataque_inicial, turno);
    }

    double promedio = static_cast<double>(suma_ataques) / ANALISIS_PUNTAJE;
    double puntos_calculados = 100.0 * promedio / max(1, ataque_inicial);

    double puntos_limitados = clamp(round(puntos_calculados), 60.0, 180.0);
    return static_cast<int>(puntos_limitados);
}
