#include "bot.hpp"
#include "combate.hpp"
#include "funciones.hpp"
#include "jugador.hpp"
#include "menu.hpp"
#include "puntos.hpp"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <random>
#include <stdexcept>
#include <vector>

using namespace std;

void mostrar_reglas() {
    mostrar_aviso("COMO JUGAR", {
        "1. Cada jugador tiene el mismo presupuesto de integrantes.",
        "2. Se crean entre 3 y 10 escuadrones.",
        "3. Ambos jugadores comparten el ataque de cada ronda.",
        "4. En tu turno puedes ATACAR o DUPLICAR.",
        "5. Cada escuadron puede duplicarse como maximo 2 veces.",
        "6. Eliminar un equipo suma sus puntos originales.",
        "7. Perder un equipo resta esa misma cantidad de puntos.",
        "8. Gana quien elimine al rival o tenga mas puntos en 30 rondas.",
        "9. El modo de un jugador tiene bot facil, normal y dificil."
    });
}

void mostrar_catalogo(const vector<Funcion>& funciones) {
    map<size_t, vector<const Funcion*>> familias;
    for (const Funcion& funcion : funciones) {
        familias[funcion.familia].push_back(&funcion);
    }

    vector<size_t> ids_familias;
    vector<string> opciones_familias;

    for (const auto& [id, variantes] : familias) {
        ids_familias.push_back(id);
        opciones_familias.push_back(
            to_string(id + 1) + ". " + variantes.front()->nombre()
            + " (" + to_string(variantes.size())
            + (variantes.size() == 1 ? " funcion)" : " funciones)")
        );
    }

    while (true) {
        int familia_elegida = seleccionar_opcion(
            "CATALOGO DE FUNCIONES - FAMILIAS",
            {"Funciones disponibles: " + to_string(funciones.size()),
             "Elige una familia para ver sus formulas."},
            opciones_familias,
            true
        );

        if (familia_elegida == -1) return; // Esc: menu principal.

        size_t id = ids_familias[static_cast<size_t>(familia_elegida)];
        const vector<const Funcion*>& variantes = familias.at(id);
        const string nombre_familia = variantes.front()->nombre();

        vector<string> opciones_funciones;
        for (const Funcion* funcion : variantes) {
            string formula = funcion->formula();
            replace(formula.begin(), formula.end(), '\n', ' ');

            opciones_funciones.push_back(
                "Variante " + to_string(funcion->variante) + ": " + formula
            );
        }

        int seleccion_actual = 0;
        while (true) {
            int elegida = seleccionar_opcion(
                "FAMILIA: " + nombre_familia,
                {"Funciones en esta familia: " + to_string(variantes.size()),
                 "Selecciona una formula para verla completa."},
                opciones_funciones,
                true,
                seleccion_actual
            );

            if (elegida == -1) break; // Esc: regresar a familias.
            seleccion_actual = elegida; // Recordar la posicion del cursor.

            const Funcion& funcion = *variantes[static_cast<size_t>(elegida)];
            vector<string> detalles = {
                "Familia: " + funcion.nombre(),
                "Variante: " + to_string(funcion.variante),
                "",
                "EXPRESION MATEMATICA:"
            };

            istringstream lector(funcion.formula());
            string linea;
            while (getline(lector, linea)) {
                detalles.push_back(linea);
            }

            mostrar_aviso("DETALLE DE FUNCION", detalles);
        }
    }
}

string formula_corta(const Funcion& funcion) {
    string texto = funcion.formula();
    replace(texto.begin(), texto.end(), '\n', ' ');
    return texto;
}

DificultadBot elegir_dificultad() {
    int seleccion = seleccionar_opcion("DIFICULTAD DEL BOT",
        {"Elige como tomara decisiones la computadora:"},
        {"FACIL - Acciones aleatorias",
         "NORMAL - Busca eliminaciones",
         "DIFICIL - Evalua ataque y defensa"}, false);

    if (seleccion == 0) return DificultadBot::Facil;
    if (seleccion == 1) return DificultadBot::Normal;
    return DificultadBot::Dificil;
}

void iniciar_partida(const vector<Funcion>& funciones, mt19937& generador,
                    bool contra_bot) {
    DificultadBot dificultad = DificultadBot::Normal;
    if (contra_bot) dificultad = elegir_dificultad();
    uniform_int_distribution<size_t> distribucion(0, funciones.size() - 1);
    const Funcion& seleccionada = funciones[distribucion(generador)];

    int presupuesto = calculadora_puntos(seleccionada, ATAQUE_INICIAL);

    const string funcion_resumen = formula_corta(seleccionada);

    Jugador jugador1 = crear_jugador("Jugador 1", presupuesto, funcion_resumen);
    if (contra_bot) {
        Jugador computadora = crear_bot(presupuesto, dificultad, generador);
        vector<string> datos = {
            "La computadora ha creado sus escuadrones:",
            "Presupuesto total: " + to_string(presupuesto)
        };
        for (size_t i = 0; i < computadora.escuadrones.size(); ++i) {
            datos.push_back("E" + to_string(i + 1) + ": "
                + to_string(computadora.escuadrones[i].integrantes_iniciales)
                + " integrantes");
        }
        mostrar_aviso("FORMACION DE LA COMPUTADORA", datos);
        jugar_combate_vs_bot(jugador1, computadora, seleccionada, dificultad, generador);
    } else {
        Jugador jugador2 = crear_jugador("Jugador 2", presupuesto, funcion_resumen);
        jugar_combate(jugador1, jugador2, seleccionada);
    }
}

int main() {
    try {
        SesionPantalla sesion;
        const vector<Funcion> funciones = generar_funciones();
        random_device semilla;
        mt19937 generador(semilla());

        while (true) {
            OpcionMenu opcion = mostrar_menu_principal();

            switch (opcion) {
                case OpcionMenu::JugarBot:
                    iniciar_partida(funciones, generador, true);
                    break;
                case OpcionMenu::Jugar:
                    iniciar_partida(funciones, generador, false);
                    break;
                case OpcionMenu::Reglas:
                    mostrar_reglas();
                    break;
                case OpcionMenu::Funciones:
                    mostrar_catalogo(funciones);
                    break;
                case OpcionMenu::Salir:
                    limpiar_pantalla();
                    return 0;
            }
        }
    } catch (const exception& error) {
        cerr << "\nError: " << error.what() << '\n';
        return 1;
    }
}
