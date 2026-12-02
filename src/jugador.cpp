#include "jugador.hpp"
#include "menu.hpp"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace std;

Jugador crear_jugador(const string& nombre, int presupuesto,
                     const string& funcion_elegida) {
    if (presupuesto < MIN_ESCUADRONES) {
        throw invalid_argument("Presupuesto insuficiente para crear tres escuadrones.");
    }

    Jugador jugador;
    jugador.nombre = nombre;

    vector<string> informacion = {
        "JUGADOR: " + nombre,
        "PRESUPUESTO: " + to_string(presupuesto) + " integrantes",
        "MINIMO: 3 ESCUADRONES   |   MAXIMO: 10 ESCUADRONES"
    };
    if (!funcion_elegida.empty()) {
        informacion.insert(informacion.begin(), "FUNCION: " + funcion_elegida);
    }

    const int cantidad = seleccionar_cantidad(
        "FORMACION - CANTIDAD DE ESCUADRONES",
        informacion,
        MIN_ESCUADRONES,
        min(MAX_ESCUADRONES, presupuesto),
        MIN_ESCUADRONES
    );

    jugador.escuadrones.reserve(static_cast<size_t>(cantidad));
    int restantes = presupuesto;

    for (int i = 0; i < cantidad; ++i) {
        const int pendientes = cantidad - i - 1;
        const int maximo = restantes - pendientes;
        int integrantes = restantes;

        if (pendientes > 0) {
            vector<string> datos = {
                "JUGADOR: " + nombre,
                "ESCUADRON: " + to_string(i + 1) + " / " + to_string(cantidad),
                "INTEGRANTES POR REPARTIR: " + to_string(restantes),
                "RESERVADOS PARA LOS SIGUIENTES: " + to_string(pendientes),
                ""
            };
            for (size_t j = 0; j < jugador.escuadrones.size(); ++j) {
                datos.push_back("E" + to_string(j + 1) + ": "
                                + to_string(jugador.escuadrones[j].integrantes_iniciales)
                                + " integrantes");
            }

            // enter acepta propuesta, flechas mueven
            const int sugerencia = max(1, restantes / (pendientes + 1));
            integrantes = seleccionar_cantidad(
                "FORMACION - INTEGRANTES DEL ESCUADRON",
                datos, 1, maximo, sugerencia
            );
        }

        jugador.escuadrones.push_back({
            integrantes,
            integrantes,
            integrantes * PUNTOS_POR_INTEGRANTE
        });
        restantes -= integrantes;
    }

    vector<string> resumen = {
        "JUGADOR: " + nombre,
        "PRESUPUESTO TOTAL: " + to_string(presupuesto),
        "ESCUADRONES CREADOS: " + to_string(cantidad),
        ""
    };
    for (int i = 0; i < cantidad; ++i) {
        resumen.push_back("E" + to_string(i + 1) + ": "
                         + to_string(jugador.escuadrones[i].integrantes_iniciales)
                         + " integrantes");
    }
    resumen.push_back("TODOS LOS INTEGRANTES ASIGNADOS.");
    mostrar_aviso("FORMACION COMPLETADA", resumen);
    return jugador;
}

void mostrar_jugador(const Jugador& jugador) {
    cout << "\n===== " << jugador.nombre << " =====\n";
    int total = 0;

    for (size_t i = 0; i < jugador.escuadrones.size(); ++i) {
        const Escuadron& equipo = jugador.escuadrones[i];
        cout << "Escuadron " << i + 1 << ": "
             << equipo.integrantes_actuales << " integrantes"
             << " | Valor: " << equipo.valor_puntos << " puntos\n";
        total += equipo.integrantes_actuales;
    }

    cout << "Total de integrantes: " << total << '\n';
    cout << "Puntuacion de combate: " << jugador.puntuacion << '\n';
}
