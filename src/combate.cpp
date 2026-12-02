#include "combate.hpp"
#include "entrada.hpp"
#include "menu.hpp"

#include <algorithm>
#include <random>
#include <stdexcept>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <unistd.h>

using namespace std;

// reglas

int contar_escuadrones_vivos(const Jugador& jugador) {
    int vivos = 0;
    for (const Escuadron& equipo : jugador.escuadrones) {
        if (equipo.integrantes_actuales > 0) ++vivos;
    }
    return vivos;
}

bool atacar_escuadron(Jugador& atacante, Jugador& defensor,
                      size_t indice_objetivo, int fuerza) {
    if (indice_objetivo >= defensor.escuadrones.size() || fuerza < 1) {
        return false;
    }

    Escuadron& objetivo = defensor.escuadrones[indice_objetivo];
    if (objetivo.integrantes_actuales == 0) return false;

    int dano = min(objetivo.integrantes_actuales, fuerza);
    objetivo.integrantes_actuales -= dano;

    if (objetivo.integrantes_actuales == 0) {
        atacante.puntuacion += objetivo.valor_puntos;
        defensor.puntuacion -= objetivo.valor_puntos;
        ++atacante.eliminaciones;
        ++defensor.escuadrones_perdidos;
    }
    return true;
}

bool duplicar_escuadron(Jugador& jugador, size_t indice_escuadron) {
    if (indice_escuadron >= jugador.escuadrones.size()) {
        return false;
    }

    Escuadron& equipo = jugador.escuadrones[indice_escuadron];
    if (equipo.integrantes_actuales == 0 || equipo.duplicaciones >= MAX_DUPLICACIONES
        || equipo.integrantes_actuales > numeric_limits<int>::max() / 2) {
        return false;
    }

    equipo.integrantes_actuales *= 2;
    ++equipo.duplicaciones;
    return true;
}

// menu combate

namespace {

bool puede_duplicar(const Jugador& jugador) {
    for (const Escuadron& equipo : jugador.escuadrones) {
        if (equipo.integrantes_actuales > 0
            && equipo.duplicaciones < MAX_DUPLICACIONES
            && equipo.integrantes_actuales <= numeric_limits<int>::max() / 2) {
            return true;
        }
    }
    return false;
}

string resumen_equipo(const Jugador& jugador, size_t indice) {
    if (indice >= jugador.escuadrones.size()) return "";

    const Escuadron& equipo = jugador.escuadrones[indice];
    ostringstream texto;
    texto << "E" << indice + 1 << ": ";

    if (equipo.integrantes_actuales == 0) {
        texto << "ELIMINADO";
    } else {
        texto << equipo.integrantes_actuales << " integrantes"
              << " | " << equipo.valor_puntos << " pts"
              << " | " << equipo.duplicaciones << "/" << MAX_DUPLICACIONES;
    }
    return texto.str();
}

vector<string> preparar_tablero(const Jugador& jugador1,
                               const Jugador& jugador2,
                               const Funcion& funcion,
                               int ronda, int fuerza,
                               const string& turno_de) {
    vector<string> datos;
    datos.push_back("RONDA " + to_string(ronda) + "/" + to_string(MAX_RONDAS)
                    + "  |  ATAQUE ACTUAL: " + to_string(fuerza));
    string formula = funcion.formula();
    replace(formula.begin(), formula.end(), '\n', ' ');
    datos.push_back("FUNCION: " + formula);
    datos.push_back("");

    const string titulo1 = jugador1.nombre + "  [" + to_string(jugador1.puntuacion) + " pts]";
    const string titulo2 = jugador2.nombre + "  [" + to_string(jugador2.puntuacion) + " pts]";
    ostringstream cabecera;
    cabecera << left << setw(43) << titulo1 << " | " << titulo2;
    datos.push_back(cabecera.str());

    size_t cantidad = max(jugador1.escuadrones.size(), jugador2.escuadrones.size());
    for (size_t i = 0; i < cantidad; ++i) {
        ostringstream linea;
        linea << left << setw(43) << resumen_equipo(jugador1, i)
              << " | " << resumen_equipo(jugador2, i);
        datos.push_back(linea.str());
    }

    datos.push_back("");
    datos.push_back("TURNO DE: " + turno_de);
    return datos;
}

// El usuario ve únicamente los escuadrones que pueden seleccionarse.
int seleccionar_escuadron(const Jugador& jugador,
                         bool para_duplicar,
                         const vector<string>& tablero) {
    vector<size_t> indices;
    vector<string> opciones;

    for (size_t i = 0; i < jugador.escuadrones.size(); ++i) {
        const Escuadron& equipo = jugador.escuadrones[i];
        if (equipo.integrantes_actuales <= 0) continue;
        if (para_duplicar &&
            (equipo.duplicaciones >= MAX_DUPLICACIONES ||
             equipo.integrantes_actuales > numeric_limits<int>::max() / 2)) {
            continue;
        }

        indices.push_back(i);
        opciones.push_back(resumen_equipo(jugador, i));
    }

    if (opciones.empty()) return -1;

    int eleccion = seleccionar_opcion(
        para_duplicar ? "DUPLICAR - ELIGE TU ESCUADRON"
                      : "ATACAR - ELIGE ESCUADRON ENEMIGO",
        tablero, opciones, true
    );

    if (eleccion < 0) return -1; 
    return static_cast<int>(indices[static_cast<size_t>(eleccion)]);
}

void realizar_turno(Jugador& actual, Jugador& rival,
                   const Jugador& jugador1, const Jugador& jugador2,
                   const Funcion& funcion, int ronda, int fuerza) {
    while (true) {
        const vector<string> tablero = preparar_tablero(
            jugador1, jugador2, funcion, ronda, fuerza, actual.nombre
        );

        vector<string> acciones = {"ATACAR"};
        const bool hay_duplicaciones = puede_duplicar(actual);
        if (hay_duplicaciones) acciones.push_back("DUPLICAR");

        int accion = seleccionar_opcion(
            "COMBATE - ELIGE UNA ACCION", tablero, acciones, false
        );
        if (accion < 0) {
            throw runtime_error("La entrada termino antes de elegir una accion.");
        }

        if (accion == 0) {
            int indice = seleccionar_escuadron(rival, false, tablero);
            if (indice < 0) continue; 

            Escuadron& objetivo = rival.escuadrones[static_cast<size_t>(indice)];
            int antes = objetivo.integrantes_actuales;
            const int puntos = objetivo.valor_puntos;

            if (!atacar_escuadron(actual, rival, static_cast<size_t>(indice), fuerza)) {
                continue;
            }

            vector<string> resultado = {
                actual.nombre + " ataco al escuadron " + to_string(indice + 1)
                    + " de " + rival.nombre + ".",
                "Integrantes eliminados: " + to_string(antes - objetivo.integrantes_actuales),
                "Integrantes restantes: " + to_string(objetivo.integrantes_actuales)
            };
            if (objetivo.integrantes_actuales == 0) {
                resultado.push_back("ESCUADRON ELIMINADO!");
                resultado.push_back("+" + to_string(puntos) + " pts para " + actual.nombre);
                resultado.push_back("-" + to_string(puntos) + " pts para " + rival.nombre);
            }
            mostrar_aviso("RESULTADO DEL ATAQUE", resultado);
            return;
        }

        if (accion == 1 && hay_duplicaciones) {
            int indice = seleccionar_escuadron(actual, true, tablero);
            if (indice < 0) continue; 

            Escuadron& equipo = actual.escuadrones[static_cast<size_t>(indice)];
            const int antes = equipo.integrantes_actuales;
            if (!duplicar_escuadron(actual, static_cast<size_t>(indice))) {
                continue;
            }

            mostrar_aviso("ESCUADRON DUPLICADO", {
                "Escuadron " + to_string(indice + 1) + " de " + actual.nombre,
                to_string(antes) + " -> " + to_string(equipo.integrantes_actuales)
                    + " integrantes",
                "Duplicaciones usadas: " + to_string(equipo.duplicaciones)
                    + "/" + to_string(MAX_DUPLICACIONES),
                "Valor en puntos: " + to_string(equipo.valor_puntos)
                    + " (no cambia)"
            });
            return;
        }
    }
}

void mostrar_resultado(const Jugador& jugador1, const Jugador& jugador2,
                       bool victoria_por_eliminacion) {
    const int vivos1 = contar_escuadrones_vivos(jugador1);
    const int vivos2 = contar_escuadrones_vivos(jugador2);

    const Jugador* ganador = nullptr;
    if (vivos1 == 0) {
        ganador = &jugador2;
    } else if (vivos2 == 0) {
        ganador = &jugador1;
    } else if (jugador1.puntuacion > jugador2.puntuacion) {
        ganador = &jugador1;
    } else if (jugador2.puntuacion > jugador1.puntuacion) {
        ganador = &jugador2;
    } else if (vivos1 > vivos2) {
        ganador = &jugador1;
    } else if (vivos2 > vivos1) {
        ganador = &jugador2;
    }

    const vector<string> resultado = {
        victoria_por_eliminacion ? "Victoria por eliminacion total."
                                : "Se alcanzo el limite de " + to_string(MAX_RONDAS) + " rondas.",
        "",
        jugador1.nombre + ": " + to_string(jugador1.puntuacion) + " puntos"
            + "  |  " + to_string(vivos1) + " escuadrones vivos",
        "Eliminaciones: " + to_string(jugador1.eliminaciones)
            + "  |  Equipos perdidos: " + to_string(jugador1.escuadrones_perdidos),
        "",
        jugador2.nombre + ": " + to_string(jugador2.puntuacion) + " puntos"
            + "  |  " + to_string(vivos2) + " escuadrones vivos",
        "Eliminaciones: " + to_string(jugador2.eliminaciones)
            + "  |  Equipos perdidos: " + to_string(jugador2.escuadrones_perdidos),
        "",
        ganador ? "GANADOR: " + ganador->nombre : "EMPATE."
    };

    mostrar_aviso("RESULTADO FINAL", resultado);
}

} // namespace

namespace {

void realizar_turno_bot(Jugador& bot, Jugador& rival,
                       const Jugador& jugador1, const Jugador& jugador2,
                       int ronda, int fuerza,
                       DificultadBot dificultad, mt19937& generador) {
    const AccionBot accion = elegir_accion_bot(bot, rival, fuerza, ronda,
                                              dificultad, generador);

    if (accion.tipo == TipoAccionBot::Atacar) {
        const int antes = rival.escuadrones.at(accion.escuadron).integrantes_actuales;
        const int valor = rival.escuadrones.at(accion.escuadron).valor_puntos;
        if (!atacar_escuadron(bot, rival, accion.escuadron, fuerza)) {
            throw logic_error("El bot eligio un ataque no valido.");
        }
        const int despues = rival.escuadrones.at(accion.escuadron).integrantes_actuales;
        const bool eliminado = despues == 0;
        mostrar_aviso("TURNO DE LA COMPUTADORA", {
            "RONDA " + to_string(ronda) + " | ATAQUE: " + to_string(fuerza),
            "La computadora ataco tu escuadron " + to_string(accion.escuadron + 1),
            "Integrantes eliminados: " + to_string(antes - despues),
            "Integrantes restantes: " + to_string(despues),
            eliminado ? "ESCUADRON ELIMINADO: +" + to_string(valor)
                           + " puntos para la computadora"
                      : "Tu escuadron sigue activo.",
            "MARCADOR: " + jugador1.nombre + " " + to_string(jugador1.puntuacion)
                + " | " + jugador2.nombre + " " + to_string(jugador2.puntuacion)
        });
    } else {
        const int antes = bot.escuadrones.at(accion.escuadron).integrantes_actuales;
        if (!duplicar_escuadron(bot, accion.escuadron)) {
            throw logic_error("El bot eligio una duplicacion no valida.");
        }
        const Escuadron& equipo = bot.escuadrones.at(accion.escuadron);
        mostrar_aviso("TURNO DE LA COMPUTADORA", {
            "RONDA " + to_string(ronda) + " | ATAQUE: " + to_string(fuerza),
            "La computadora duplico su escuadron " + to_string(accion.escuadron + 1),
            to_string(antes) + " -> " + to_string(equipo.integrantes_actuales) + " integrantes",
            "Duplicaciones: " + to_string(equipo.duplicaciones) + "/"
                + to_string(MAX_DUPLICACIONES),
            "Su valor en puntos no cambia."
        });
    }
}

void jugar_combate_interno(Jugador& jugador1, Jugador& jugador2,
                           const Funcion& funcion, DificultadBot* dificultad,
                           mt19937* generador) {
    for (int ronda = 1; ronda <= MAX_RONDAS; ++ronda) {
        const int fuerza = static_cast<int>(funcion.ataque(ATAQUE_INICIAL, ronda - 1));

        realizar_turno(jugador1, jugador2, jugador1, jugador2, funcion, ronda, fuerza);
        if (contar_escuadrones_vivos(jugador2) == 0) {
            mostrar_resultado(jugador1, jugador2, true);
            return;
        }

        if (dificultad != nullptr && generador != nullptr) {
            realizar_turno_bot(jugador2, jugador1, jugador1, jugador2,
                               ronda, fuerza, *dificultad, *generador);
        } else {
            realizar_turno(jugador2, jugador1, jugador1, jugador2, funcion, ronda, fuerza);
        }
        if (contar_escuadrones_vivos(jugador1) == 0) {
            mostrar_resultado(jugador1, jugador2, true);
            return;
        }
    }
    mostrar_resultado(jugador1, jugador2, false);
}

} // namespace

void jugar_combate(Jugador& jugador1, Jugador& jugador2, const Funcion& funcion) {
    jugar_combate_interno(jugador1, jugador2, funcion, nullptr, nullptr);
}

void jugar_combate_vs_bot(Jugador& humano, Jugador& bot,
                          const Funcion& funcion, DificultadBot dificultad,
                          mt19937& generador) {
    jugar_combate_interno(humano, bot, funcion, &dificultad, &generador);
}
