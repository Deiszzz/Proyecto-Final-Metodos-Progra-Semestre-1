#include "bot.hpp"
#include "combate.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

using namespace std;

namespace {

// reune equipos vivos
vector<size_t> objetivos_vivos(const Jugador& jugador) {
    vector<size_t> indices;
    for (size_t i = 0; i < jugador.escuadrones.size(); ++i) {
        if (jugador.escuadrones[i].integrantes_actuales > 0) {
            indices.push_back(i);
        }
    }
    return indices;
}

// equipo eliminado o duplicado al maximo ya no se duplica
vector<size_t> duplicaciones_posibles(const Jugador& jugador) {
    vector<size_t> indices;
    for (size_t i = 0; i < jugador.escuadrones.size(); ++i) {
        const Escuadron& equipo = jugador.escuadrones[i];
        if (equipo.integrantes_actuales > 0 &&
            equipo.duplicaciones < MAX_DUPLICACIONES &&
            equipo.integrantes_actuales <= numeric_limits<int>::max() / 2) {
            indices.push_back(i);
        }
    }
    return indices;
}

size_t elemento_aleatorio(const vector<size_t>& indices, mt19937& generador) {
    uniform_int_distribution<size_t> distribucion(0, indices.size() - 1);
    return indices[distribucion(generador)];
}

// objetivi en peligro de eliminacion = prioridad.
size_t objetivo_mas_conveniente(const Jugador& rival, int fuerza) {
    size_t mejor = 0;
    double mejor_valor = -1.0;
    for (size_t i = 0; i < rival.escuadrones.size(); ++i) {
        const Escuadron& equipo = rival.escuadrones[i];
        if (equipo.integrantes_actuales <= 0) continue;

        const int dano = min(fuerza, equipo.integrantes_actuales);
        const double valor = (dano == equipo.integrantes_actuales ? 1000.0 : 0.0)
            + (static_cast<double>(dano) / equipo.integrantes_actuales)
              * equipo.valor_puntos;
        if (valor > mejor_valor) {
            mejor_valor = valor;
            mejor = i;
        }
    }
    return mejor;
}

// bot dificultad normal

AccionBot elegir_normal(const Jugador& bot, const Jugador& rival,
                        const vector<size_t>& duplicables,
                        int fuerza, int ronda, mt19937& generador) {
    const size_t objetivo = objetivo_mas_conveniente(rival, fuerza);

    // no ignorar eliminaciones inmediatas
    if (rival.escuadrones[objetivo].integrantes_actuales <= fuerza) {
        return {TipoAccionBot::Atacar, objetivo};
    }

    // protege equipo importante
    // originales valiosos = prioridad
    size_t proteger = bot.escuadrones.size();
    double mejor_riesgo = -1.0;

    if (ronda <= MAX_RONDAS - 2) {
        for (size_t i : duplicables) {
            const Escuadron& equipo = bot.escuadrones[i];
            if (equipo.integrantes_actuales > 3 * fuerza) continue;

            const double riesgo = static_cast<double>(fuerza)
                                  / equipo.integrantes_actuales;
            const double valor = riesgo * equipo.valor_puntos
                                 / (1.0 + equipo.duplicaciones * 0.4);
            if (valor > mejor_riesgo) {
                mejor_riesgo = valor;
                proteger = i;
            }
        }

        if (proteger != bot.escuadrones.size()) {
            const Escuadron& equipo = bot.escuadrones[proteger];
            // peligro inmediato (2/3 golpes) = duplicar sin dudar
            // alterna defensa y ataque para no volverse predecible.
            int probabilidad = equipo.integrantes_actuales <= fuerza ? 100
                             : equipo.integrantes_actuales <= 2 * fuerza ? 70 : 35;
            uniform_int_distribution<int> dado(1, 100);
            if (dado(generador) <= probabilidad) {
                return {TipoAccionBot::Duplicar, proteger};
            }
        }
    }
    return {TipoAccionBot::Atacar, objetivo};
}

// bot dificutad difickl

// prueba todas las psobiilidades y acciones legales
vector<AccionBot> acciones_disponibles(const Jugador& actual,
                                      const Jugador& enemigo) {
    vector<AccionBot> acciones;
    for (size_t i : objetivos_vivos(enemigo)) {
        acciones.push_back({TipoAccionBot::Atacar, i});
    }
    for (size_t i : duplicaciones_posibles(actual)) {
        acciones.push_back({TipoAccionBot::Duplicar, i});
    }
    return acciones;
}

// simula accion.
void simular_accion(Jugador& actual, Jugador& enemigo,
                    const AccionBot& accion, int fuerza) {
    if (accion.tipo == TipoAccionBot::Atacar) {
        atacar_escuadron(actual, enemigo, accion.escuadron, fuerza);
    } else {
        duplicar_escuadron(actual, accion.escuadron);
    }
}

// cuantos golpes le queda a un escuadron
int golpes_restantes(const Escuadron& equipo, int fuerza) {
    return (equipo.integrantes_actuales - 1) / fuerza + 1;
}

// recompensa el progreso hacia eliminaciones, pero ca da vez menos
// cuando un objetivo requiere muchos turnos (o ya queda poco tiempo).
double potencial_eliminaciones(const Jugador& jugador, int fuerza,
                              int rondas_restantes) {
    double potencial = 0.0;
    for (const Escuadron& equipo : jugador.escuadrones) {
        if (equipo.integrantes_actuales <= 0) continue;

        int golpes = golpes_restantes(equipo, fuerza);
        if (golpes > rondas_restantes + 1) continue;

        // un equipo a un golpe aporta mucho más que uno a cinco golpes.
        double cercania = 1.0 / (golpes * golpes);
        potencial += equipo.valor_puntos * cercania;
    }
    return potencial;
}

// se puntua desde el punto de vista de la computadora: mas alto es mejor.
double evaluar_estado(const Jugador& bot, const Jugador& rival,
                      int fuerza, int rondas_restantes) {
    const int vivos_bot = contar_escuadrones_vivos(bot);
    const int vivos_rival = contar_escuadrones_vivos(rival);

    // ganar o perder por eliminacion total = prioridad
    if (vivos_rival == 0) return 1'000'000.0;
    if (vivos_bot == 0) return -1'000'000.0;

    // los puntos del marcador son lo más importante al final de la partida.
    double resultado = 2.0 * (bot.puntuacion - rival.puntuacion);

    // no basta con infligir daño: interesa dejar objetivos cerca de caer.
    // duplicar sirve para reducir la vulnerabilidad de equipos valiosos.
    double peso_futuro = min(1.0, rondas_restantes / 4.0);
    resultado += peso_futuro * (
        0.85 * potencial_eliminaciones(rival, fuerza, rondas_restantes)
        - 1.00 * potencial_eliminaciones(bot, fuerza, rondas_restantes)
    );

    // si hay empate de puntuacion, gana el que tenga mas equipos vivios
    resultado += 1.5 * (vivos_bot - vivos_rival);
    return resultado;
}

// bsuqueda 3 acciones
// en la ronda 30 solo queda la acción del bot.
// se supone la misma fuerza para estas jugadas futuras; es una estimación.
double buscar_jugada(const Jugador& bot, const Jugador& rival,
                     int fuerza, int rondas_restantes,
                     int profundidad, bool turno_bot,
                     double alfa, double beta) {
    if (profundidad == 0 || contar_escuadrones_vivos(bot) == 0 ||
        contar_escuadrones_vivos(rival) == 0) {
        return evaluar_estado(bot, rival, fuerza, rondas_restantes);
    }

    const vector<AccionBot> acciones = turno_bot
        ? acciones_disponibles(bot, rival)
        : acciones_disponibles(rival, bot);

    if (acciones.empty()) {
        return evaluar_estado(bot, rival, fuerza, rondas_restantes);
    }

    double mejor = turno_bot ? -numeric_limits<double>::infinity()
                            : numeric_limits<double>::infinity();

    for (const AccionBot& accion : acciones) {
        Jugador siguiente_bot = bot;
        Jugador siguiente_rival = rival;

        if (turno_bot) {
            simular_accion(siguiente_bot, siguiente_rival, accion, fuerza);
        } else {
            simular_accion(siguiente_rival, siguiente_bot, accion, fuerza);
        }

        // Una acción del bot completa otra ronda virtual.
        const int siguientes = turno_bot ? max(0, rondas_restantes - 1)
                                         : rondas_restantes;
        const double valor = buscar_jugada(
            siguiente_bot, siguiente_rival, fuerza, siguientes,
            profundidad - 1, !turno_bot, alfa, beta
        );

        if (turno_bot) {
            mejor = max(mejor, valor);
            alfa = max(alfa, mejor);
        } else {
            mejor = min(mejor, valor);
            beta = min(beta, mejor);
        }
        if (beta <= alfa) break; // poda alfa-beta: descarta ramas innecesarias.
    }
    return mejor;
}

AccionBot elegir_dificil(const Jugador& bot, const Jugador& rival,
                         int fuerza, int ronda) {
    const vector<AccionBot> acciones = acciones_disponibles(bot, rival);
    const int rondas_restantes = MAX_RONDAS - ronda;
    const int profundidad = rondas_restantes > 0 ? 2 : 0;

    double mejor_valor = -numeric_limits<double>::infinity();
    AccionBot mejor_accion = acciones.front();

    for (const AccionBot& accion : acciones) {
        Jugador siguiente_bot = bot;
        Jugador siguiente_rival = rival;
        simular_accion(siguiente_bot, siguiente_rival, accion, fuerza);

        double valor = buscar_jugada(
            siguiente_bot, siguiente_rival, fuerza, rondas_restantes,
            profundidad, false,
            -numeric_limits<double>::infinity(),
             numeric_limits<double>::infinity()
        );

        if (accion.tipo == TipoAccionBot::Atacar) valor += 0.001;
        if (valor > mejor_valor) {
            mejor_valor = valor;
            mejor_accion = accion;
        }
    }
    return mejor_accion;
}

} // namespace

Jugador crear_bot(int presupuesto, DificultadBot dificultad, mt19937& generador) {
    if (presupuesto < MIN_ESCUADRONES) {
        throw invalid_argument("Presupuesto insuficiente para formar el bot.");
    }

    int minimo = MIN_ESCUADRONES;
    int maximo = min(MAX_ESCUADRONES, presupuesto);
    if (dificultad == DificultadBot::Normal) {
        minimo = min(4, maximo);
        maximo = min(6, maximo);
    } else if (dificultad == DificultadBot::Dificil) {
        maximo = min(4, maximo);
    }

    uniform_int_distribution<int> cantidad_aleatoria(minimo, maximo);
    const int cantidad = cantidad_aleatoria(generador);
    Jugador bot;
    bot.nombre = "Computadora";
    bot.escuadrones.reserve(static_cast<size_t>(cantidad));

    int restantes = presupuesto;
    for (int i = 0; i < cantidad; ++i) {
        const int pendientes = cantidad - i - 1;
        const int maximo_actual = restantes - pendientes;
        int integrantes = restantes;

        if (pendientes > 0) {
            if (dificultad == DificultadBot::Facil) {
                uniform_int_distribution<int> reparto(1, maximo_actual);
                integrantes = reparto(generador);
            } else {
                const int equilibrio = restantes / (pendientes + 1);
                const int variacion = dificultad == DificultadBot::Dificil ? 2 : 5;
                uniform_int_distribution<int> ajuste(-variacion, variacion);
                integrantes = clamp(equilibrio + ajuste(generador), 1, maximo_actual);
            }
        }

        bot.escuadrones.push_back({integrantes, integrantes,
                                  integrantes * PUNTOS_POR_INTEGRANTE, 0});
        restantes -= integrantes;
    }
    return bot;
}

AccionBot elegir_accion_bot(const Jugador& bot, const Jugador& rival,
                           int ataque_actual, int ronda,
                           DificultadBot dificultad, mt19937& generador) {
    const vector<size_t> objetivos = objetivos_vivos(rival);
    const vector<size_t> duplicables = duplicaciones_posibles(bot);
    if (objetivos.empty()) {
        throw invalid_argument("El bot no tiene objetivos disponibles.");
    }
    if (ataque_actual < 1) {
        throw invalid_argument("El ataque debe ser positivo.");
    }

    if (dificultad == DificultadBot::Facil) {
        uniform_int_distribution<int> dado(1, 100);
        if (!duplicables.empty() && dado(generador) <= 30) {
            return {TipoAccionBot::Duplicar, elemento_aleatorio(duplicables, generador)};
        }
        return {TipoAccionBot::Atacar, elemento_aleatorio(objetivos, generador)};
    }

    if (dificultad == DificultadBot::Normal) {
        return elegir_normal(bot, rival, duplicables, ataque_actual, ronda, generador);
    }
    return elegir_dificil(bot, rival, ataque_actual, ronda);
}
