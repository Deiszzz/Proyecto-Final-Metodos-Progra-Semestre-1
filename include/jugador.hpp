#pragma once

#include <string>
#include <vector>

// limites de escuadrones
inline constexpr int MIN_ESCUADRONES = 3;
inline constexpr int MAX_ESCUADRONES = 10;
inline constexpr int PUNTOS_POR_INTEGRANTE = 1;

struct Escuadron {
    int integrantes_iniciales = 0;
    int integrantes_actuales = 0;
    int valor_puntos = 0;       // No cambia aunque el escuadrón se duplique.
    int duplicaciones = 0;      // Cuántas veces se ha duplicado durante la partida.
};

struct Jugador {
    std::string nombre;
    std::vector<Escuadron> escuadrones;
    int puntuacion = 0;          // Comienza en cero, puede ser negativa.
    int eliminaciones = 0;
    int escuadrones_perdidos = 0;
};

Jugador crear_jugador(const std::string& nombre, int presupuesto,
                     const std::string& funcion_elegida = "");
void mostrar_jugador(const Jugador& jugador);
