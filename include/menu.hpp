#pragma once

#include <string>
#include <vector>

// opciones del menu.
enum class OpcionMenu {
    JugarBot,
    Jugar,
    Reglas,
    Funciones,
    Salir
};

// pantalla temporal para el juego.

class SesionPantalla {
    bool activa = false;
public:
    SesionPantalla();
    ~SesionPantalla();
    SesionPantalla(const SesionPantalla&) = delete;
    SesionPantalla& operator=(const SesionPantalla&) = delete;
};

// centrar menu y utilizacion de flechas
OpcionMenu mostrar_menu_principal();

// fucniones para el menu.
void limpiar_pantalla();
void esperar_enter();

// menu para combate.
int seleccionar_opcion(
    const std::string& titulo,
    const std::vector<std::string>& informacion,
    const std::vector<std::string>& opciones,
    bool permitir_cancelar = true,
    int seleccion_inicial = 0
);

// muestra el resultado y espera input.
void mostrar_aviso(
    const std::string& titulo,
    const std::vector<std::string>& informacion
);

// seleccion de cantidad con flechas
int seleccionar_cantidad(
    const std::string& titulo,
    const std::vector<std::string>& informacion,
    int minimo,
    int maximo,
    int inicial
);
