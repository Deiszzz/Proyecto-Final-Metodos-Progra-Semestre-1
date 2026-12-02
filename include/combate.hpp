#pragma once

#include "bot.hpp"
#include "funciones.hpp"
#include "jugador.hpp"
#include <cstddef>
#include <random>

// maximo de rondas
inline constexpr int MAX_RONDAS = 30;

// cada escuadron puede duplicarse como maximo dos veces.
inline constexpr int MAX_DUPLICACIONES = 2;

// operaciones de combate, sirven para el bot.
int contar_escuadrones_vivos(const Jugador& jugador);
bool atacar_escuadron(Jugador& atacante, Jugador& defensor,
                      std::size_t indice_objetivo, int fuerza);
bool duplicar_escuadron(Jugador& jugador, std::size_t indice_escuadron);

// ejecuta la partida entre 2 jugadores
void jugar_combate(Jugador& jugador1, Jugador& jugador2,
                   const Funcion& funcion);

// partida 1 jugador.
void jugar_combate_vs_bot(Jugador& humano, Jugador& bot,
                          const Funcion& funcion, DificultadBot dificultad,
                          std::mt19937& generador);
