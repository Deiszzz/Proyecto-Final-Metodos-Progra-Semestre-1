#pragma once

#include "jugador.hpp"

#include <cstddef>
#include <random>

// nivel de dificultad
enum class DificultadBot {
    Facil,
    Normal,
    Dificil
};

enum class TipoAccionBot {
    Atacar,
    Duplicar
};

// Escuadron indica un indice desde 0 dentro del jugador correspondiente.
struct AccionBot {
    TipoAccionBot tipo;
    std::size_t escuadron;
};

// crea los escuadrones del bot
Jugador crear_bot(int presupuesto, DificultadBot dificultad,
                  std::mt19937& generador);

// consulta el estado actual de la partida
AccionBot elegir_accion_bot(const Jugador& bot, const Jugador& rival,
                           int ataque_actual, int ronda,
                           DificultadBot dificultad, std::mt19937& generador);
