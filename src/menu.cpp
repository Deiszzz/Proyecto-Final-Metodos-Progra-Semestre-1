#include "menu.hpp"
#include "entrada.hpp"

#include <algorithm>
#include <array>
#include <iostream>
#include <poll.h>
#include <string>
#include <sstream>
#include <stdexcept>
#include <vector>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

using namespace std;

namespace {

constexpr int ANCHO_INTERIOR = 52;
constexpr int ANCHO_MENU = ANCHO_INTERIOR + 2;
constexpr int ALTO_MENU = 18;
constexpr int FLECHA_ARRIBA = 1000;
constexpr int FLECHA_ABAJO = 1001;
constexpr int FLECHA_DERECHA = 1002;
constexpr int FLECHA_IZQUIERDA = 1003;

const array<string, 5> OPCIONES = {
    "1. JUGAR CONTRA LA COMPUTADORA",
    "2. JUGAR CON DOS PERSONAS",
    "3. COMO JUGAR",
    "4. FUNCIONES MATEMATICAS",
    "5. SALIR"
};

// restaura teclad o al salir del meni
class Teclado {
private:
    termios original{};
    bool activo = false;

public:
    Teclado() {
        if (!isatty(STDIN_FILENO) || tcgetattr(STDIN_FILENO, &original) != 0) {
            return;
        }

        termios temporal = original;
        temporal.c_lflag &= ~(ICANON | ECHO | ISIG);
        temporal.c_cc[VMIN] = 1;
        temporal.c_cc[VTIME] = 0;
        activo = (tcsetattr(STDIN_FILENO, TCSANOW, &temporal) == 0);

        if (activo) cout << "\033[?25l" << flush;
    }

    ~Teclado() {
        if (activo) {
            tcsetattr(STDIN_FILENO, TCSANOW, &original);
            cout << "\033[0m\033[?25h" << flush;
        }
    }

    bool funciona() const { return activo; }
};


int leer_tecla() {
    unsigned char tecla = 0;
    if (read(STDIN_FILENO, &tecla, 1) != 1) return -1;

    if (tecla == 3) {
        throw runtime_error("Juego interrumpido con Ctrl+C");
    }

    if (tecla != 27) return tecla;

    // esc y flechas empiezan con 27
    pollfd entrada{STDIN_FILENO, POLLIN, 0};
    if (poll(&entrada, 1, 70) <= 0) return 27;

    unsigned char inicio = 0;
    if (read(STDIN_FILENO, &inicio, 1) != 1) return 27;
    if (inicio != '[' && inicio != 'O') return 27;
    if (poll(&entrada, 1, 70) <= 0) return 27;

    unsigned char direccion = 0;
    if (read(STDIN_FILENO, &direccion, 1) != 1) return 27;
    if (direccion == 'A') return FLECHA_ARRIBA;
    if (direccion == 'B') return FLECHA_ABAJO;
    if (direccion == 'C') return FLECHA_DERECHA;
    if (direccion == 'D') return FLECHA_IZQUIERDA;
    return 27;
}


string centrar(const string& texto) {
    int libres = max(0, ANCHO_INTERIOR - static_cast<int>(texto.size()));
    return string(libres / 2, ' ') + texto + string(libres - libres / 2, ' ');
}

string repetir(const string& simbolo, int veces) {
    string resultado;
    for (int i = 0; i < veces; ++i) resultado += simbolo;
    return resultado;
}

void mover_cursor(int fila, int columna) {
    cout << "\033[" << fila << ';' << columna << 'H';
}

// centra menu segun dimensiones
void dibujar_menu(int seleccion) {
    winsize ventana{};
    ioctl(STDOUT_FILENO, TIOCGWINSZ, &ventana);

    int filas = ventana.ws_row > 0 ? ventana.ws_row : 24;
    int columnas = ventana.ws_col > 0 ? ventana.ws_col : 80;
    int fila = max(1, (filas - ALTO_MENU) / 2 + 1);
    int columna = max(1, (columnas - ANCHO_MENU) / 2 + 1);

    constexpr const char* CIAN = "\033[96m";
    constexpr const char* GRIS = "\033[90m";
    constexpr const char* NORMAL = "\033[0m";

    cout << "\033[2J\033[H";
    int renglon = 0;

    auto imprimir = [&](const string& contenido, bool resaltado = false) {
        mover_cursor(fila + renglon++, columna);
        cout << CIAN << "║" << NORMAL;
        if (resaltado) cout << "\033[7m";
        cout << centrar(contenido);
        if (resaltado) cout << NORMAL;
        cout << CIAN << "║" << NORMAL;
    };

    auto separador = [&]() {
        mover_cursor(fila + renglon++, columna);
        cout << CIAN << "╠" << repetir("═", ANCHO_INTERIOR) << "╣" << NORMAL;
    };

    mover_cursor(fila + renglon++, columna);
    cout << CIAN << "╔" << repetir("═", ANCHO_INTERIOR) << "╗" << NORMAL;
    imprimir("J U E G O   M A T E M A T I C O");
    imprimir("151 FUNCIONES  |  30 RONDAS  |  1 O 2 JUGADORES");
    separador();
    imprimir("");

    for (int i = 0; i < static_cast<int>(OPCIONES.size()); ++i) {
        imprimir(string(i == seleccion ? "> " : "  ") + OPCIONES[i], i == seleccion);
        imprimir("");
    }

    separador();
    imprimir("FLECHAS / W-S: MOVER  |  ENTER: ELEGIR  |  ESC: SALIR");
    mover_cursor(fila + renglon, columna);
    cout << CIAN << "╚" << repetir("═", ANCHO_INTERIOR) << "╝" << NORMAL;

    if (fila + ALTO_MENU + 1 <= filas) {
        mover_cursor(fila + ALTO_MENU + 1, columna);
        cout << GRIS << "C++20  -  Estrategia matematica por turnos" << NORMAL;
    }
    cout << flush;
}

// pra pruebas automaticas o terminales sin entrada interactiva.
OpcionMenu menu_numerico() {
    while (true) {
        limpiar_pantalla();
        cout << "\n===== JUEGO MATEMATICO =====\n"
             << "1) Contra computadora\n"
             << "2) Dos jugadores\n"
             << "3) Como jugar\n"
             << "4) Funciones matematicas\n"
             << "5) Salir\n"
             << "Opcion: " << flush;

        string linea;
        if (!getline(cin, linea)) return OpcionMenu::Salir;
        if (linea == "1") return OpcionMenu::JugarBot;
        if (linea == "2") return OpcionMenu::Jugar;
        if (linea == "3") return OpcionMenu::Reglas;
        if (linea == "4") return OpcionMenu::Funciones;
        if (linea == "5" || linea == "0") return OpcionMenu::Salir;
        cout << "Elige una opcion del 1 al 5.\n";
    }
}

} // namespace

SesionPantalla::SesionPantalla() {
    activa = isatty(STDIN_FILENO) && isatty(STDOUT_FILENO);
    if (activa) {
        cout << "\033[?1049h\033[H\033[2J" << flush;
    }
}

SesionPantalla::~SesionPantalla() {
    if (activa) {
        cout << "\033[0m\033[?25h\033[?1049l" << flush;
    }
}

void limpiar_pantalla() {
    if (isatty(STDOUT_FILENO)) cout << "\033[2J\033[H" << flush;
}

void esperar_enter() {
    cout << "\nPresiona Enter para volver al menu..." << flush;
    string linea;
    getline(cin, linea);
}

OpcionMenu mostrar_menu_principal() {
    winsize ventana{};
    bool dimensiones = ioctl(STDOUT_FILENO, TIOCGWINSZ, &ventana) == 0;
    if (!isatty(STDOUT_FILENO) || !isatty(STDIN_FILENO)
        || (dimensiones && (ventana.ws_col < ANCHO_MENU || ventana.ws_row < ALTO_MENU + 2))) {
        return menu_numerico();
    }

    Teclado teclado;
    if (!teclado.funciona()) return menu_numerico();

    int seleccion = 0;
    while (true) {
        dibujar_menu(seleccion);
        int tecla = leer_tecla();

        if (tecla == FLECHA_ARRIBA || tecla == 'w' || tecla == 'W') {
            seleccion = (seleccion + static_cast<int>(OPCIONES.size()) - 1)
                      % static_cast<int>(OPCIONES.size());
        } else if (tecla == FLECHA_ABAJO || tecla == 's' || tecla == 'S') {
            seleccion = (seleccion + 1) % static_cast<int>(OPCIONES.size());
        } else if (tecla == 10 || tecla == 13) {
            limpiar_pantalla();
            return static_cast<OpcionMenu>(seleccion);
        } else if (tecla >= '1' && tecla <= '5') {
            limpiar_pantalla();
            return static_cast<OpcionMenu>(tecla - '1');
        } else if (tecla == 27 || tecla == 3 || tecla == 4 || tecla == -1) {
            limpiar_pantalla();
            return OpcionMenu::Salir;
        }
    }
}

// ===========================================================
// SELECTOR REUTILIZABLE PARA EL COMBATE
// ===========================================================
namespace {


int longitud_visible(const string& texto) {
    int longitud = 0;
    for (unsigned char c : texto) {
        if ((c & 0xC0) != 0x80) ++longitud;
    }
    return longitud;
}

string recortar(const string& texto, int limite) {
    if (longitud_visible(texto) <= limite) return texto;
    string resultado;
    int usados = 0;
    for (size_t i = 0; i < texto.size() && usados < limite - 3;) {
        const unsigned char c = static_cast<unsigned char>(texto[i]);
        size_t bytes = (c < 0x80) ? 1 :
                       (c < 0xE0) ? 2 :
                       (c < 0xF0) ? 3 : 4;
        if (i + bytes > texto.size()) break;
        resultado.append(texto, i, bytes);
        i += bytes;
        ++usados;
    }
    return resultado + "...";
}

string ajustar(const string& texto, int ancho, bool centrado = false) {
    string resultado = recortar(texto, ancho);
    int espacios = max(0, ancho - longitud_visible(resultado));
    int izquierda = centrado ? espacios / 2 : 0;
    return string(izquierda, ' ') + resultado
         + string(espacios - izquierda, ' ');
}


void dibujar_selector(const string& titulo,
                     const vector<string>& informacion,
                     const vector<string>& opciones,
                     int seleccion, bool cancelable, int columnas, int filas,
                     const string& instrucciones = "") {
    constexpr const char* COLOR = "\033[96m";
    constexpr const char* NORMAL = "\033[0m";

    const int interior = min(92, columnas - 6);
    const int ancho_cuadro = interior + 4;

    const int disponibles = max(2, filas - 9);
    int visibles_opciones = min(static_cast<int>(opciones.size()),
                               max(1, disponibles / 3));
    const int visibles_info = min(static_cast<int>(informacion.size()),
                                 max(0, disponibles - visibles_opciones));
    visibles_opciones = min(static_cast<int>(opciones.size()),
                           max(1, disponibles - visibles_info));
    const int alto_cuadro = visibles_info + visibles_opciones + 7;
    const int columna = max(1, (columnas - ancho_cuadro) / 2 + 1);
    const int fila = max(1, (filas - alto_cuadro) / 2 + 1);

    cout << "\033[H\033[2J";
    int y = fila;
    auto mover = [&](int fila_actual) { mover_cursor(fila_actual, columna); };
    auto borde = [&](const char* inicio, const char* fin) {
        mover(y++);
        cout << COLOR << inicio << repetir("═", interior + 2) << fin << NORMAL;
    };
    auto renglon = [&](const string& contenido, bool centrado = false, bool resaltado = false) {
        mover(y++);
        cout << COLOR << "║ " << NORMAL;
        if (resaltado) cout << "\033[7m";
        cout << ajustar(contenido, interior, centrado);
        if (resaltado) cout << NORMAL;
        cout << COLOR << " ║" << NORMAL;
    };

    borde("╔", "╗");
    renglon(titulo, true);
    borde("╠", "╣");

    for (int i = 0; i < visibles_info; ++i) {
        const bool truncado = i == visibles_info - 1
                              && visibles_info < static_cast<int>(informacion.size());
        renglon(truncado ? "... MAS INFORMACION EN EL TABLERO" : informacion[i]);
    }

    borde("╠", "╣");
    const int desde = max(0, min(seleccion - visibles_opciones + 1,
                                 static_cast<int>(opciones.size()) - visibles_opciones));
    for (int i = desde; i < desde + visibles_opciones; ++i) {
        const string marca = i == seleccion ? "> " : "  ";
        renglon(marca + opciones[i], false, i == seleccion);
    }

    borde("╠", "╣");
    renglon(instrucciones.empty()
                ? (cancelable ? "FLECHAS/W-S: MOVER  |  ENTER: ELEGIR  |  ESC: VOLVER"
                             : "FLECHAS/W-S: MOVER  |  ENTER: ELEGIR")
                : instrucciones, true);
    borde("╚", "╝");
    cout << flush;
}

int seleccionar_por_numero(const string& titulo,
                          const vector<string>& informacion,
                          const vector<string>& opciones,
                          bool cancelar) {
    while (true) {
        limpiar_pantalla();
        cout << "\n===== " << titulo << " =====\n";
        for (const string& linea : informacion) cout << linea << '\n';
        for (size_t i = 0; i < opciones.size(); ++i) {
            cout << i + 1 << ") " << opciones[i] << '\n';
        }
        if (cancelar) cout << "0) Volver\n";
        cout << "Opcion: " << flush;

        string linea;
        if (!getline(cin, linea)) return -1;
        istringstream lector(linea);
        int numero;
        char sobrante;
        if (!(lector >> numero) || (lector >> sobrante)) {
            cout << "Introduce un numero valido.\n";
            continue;
        }
        if (cancelar && numero == 0) return -1;
        if (numero >= 1 && numero <= static_cast<int>(opciones.size())) {
            return numero - 1;
        }
        cout << "Elige una de las opciones disponibles.\n";
    }
}

} // namespace

int seleccionar_opcion(const string& titulo,
                      const vector<string>& informacion,
                      const vector<string>& opciones,
                      bool permitir_cancelar, int seleccion_inicial) {
    if (opciones.empty()) return -1;

    winsize ventana{};
    const bool tiene_tamano = ioctl(STDOUT_FILENO, TIOCGWINSZ, &ventana) == 0;
    const int columnas = (tiene_tamano && ventana.ws_col > 0) ? ventana.ws_col : 80;
    const int filas = (tiene_tamano && ventana.ws_row > 0) ? ventana.ws_row : 24;
    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO) ||
        columnas < 50 || filas < 10) {
        return seleccionar_por_numero(titulo, informacion, opciones, permitir_cancelar);
    }

    Teclado teclado;
    if (!teclado.funciona()) {
        return seleccionar_por_numero(titulo, informacion, opciones, permitir_cancelar);
    }
    int seleccion = clamp(seleccion_inicial, 0, static_cast<int>(opciones.size()) - 1);

    while (true) {
        dibujar_selector(titulo, informacion, opciones, seleccion,
                         permitir_cancelar, columnas, filas);
        const int tecla = leer_tecla();

        if (tecla == FLECHA_ARRIBA || tecla == 'w' || tecla == 'W') {
            seleccion = (seleccion + static_cast<int>(opciones.size()) - 1)
                      % static_cast<int>(opciones.size());
        } else if (tecla == FLECHA_ABAJO || tecla == 's' || tecla == 'S') {
            seleccion = (seleccion + 1) % static_cast<int>(opciones.size());
        } else if (tecla == 10 || tecla == 13) {
            return seleccion;
        } else if (tecla >= '1' && tecla <= '9' &&
                   tecla - '1' < static_cast<int>(opciones.size())) {
            return tecla - '1';
        } else if (tecla == 27 && permitir_cancelar) {
            return -1;
        } else if (tecla == -1) {
            return -1;
        }
    }
}

void mostrar_aviso(const string& titulo, const vector<string>& informacion) {
    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO)) {
        cout << "\n" << titulo << '\n';
        for (const string& linea : informacion) cout << linea << '\n';
        return;
    }
    seleccionar_opcion(titulo, informacion, {"CONTINUAR"}, false);
}

int seleccionar_cantidad(const string& titulo, const vector<string>& informacion,
                        int minimo, int maximo, int inicial) {
    if (minimo > maximo) throw invalid_argument("Rango de seleccion invalido.");

    // Permite las mismas pruebas por stdin que usaba antes la creacion de equipos.
    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO)) {
        cout << "\n===== " << titulo << " =====\n";
        for (const string& linea : informacion) cout << linea << '\n';
        return leer_entero("Elige un numero (" + to_string(minimo)
                           + " a " + to_string(maximo) + "): ", minimo, maximo);
    }

    winsize ventana{};
    ioctl(STDOUT_FILENO, TIOCGWINSZ, &ventana);
    const int columnas = ventana.ws_col > 0 ? ventana.ws_col : 80;
    const int filas = ventana.ws_row > 0 ? ventana.ws_row : 24;
    if (columnas < 50 || filas < 12) {
        limpiar_pantalla();
        return leer_entero(titulo + " (" + to_string(minimo) + "-"
                           + to_string(maximo) + "): ", minimo, maximo);
    }

    Teclado teclado;
    if (!teclado.funciona()) {
        return leer_entero(titulo + ": ", minimo, maximo);
    }

    int valor = clamp(inicial, minimo, maximo);
    while (true) {
        dibujar_selector(titulo, informacion,
            {"<  " + to_string(valor) + "  >   [MIN: "
                 + to_string(minimo) + " / MAX: " + to_string(maximo) + "]"},
            0, false, columnas, filas,
            "ARRIBA/ABAJO: +/-1  |  IZQ/DER: +/-10  |  ENTER: ELEGIR");

        const int tecla = leer_tecla();
        if (tecla == FLECHA_ARRIBA || tecla == 'w' || tecla == 'W') {
            valor = min(maximo, valor + 1);
        } else if (tecla == FLECHA_ABAJO || tecla == 's' || tecla == 'S') {
            valor = max(minimo, valor - 1);
        } else if (tecla == FLECHA_DERECHA || tecla == 'd' || tecla == 'D') {
            valor = min(maximo, valor + 10);
        } else if (tecla == FLECHA_IZQUIERDA || tecla == 'a' || tecla == 'A') {
            valor = max(minimo, valor - 10);
        } else if (tecla == 10 || tecla == 13) {
            return valor;
        } else if (tecla == -1 || tecla == 3 || tecla == 4) {
            throw runtime_error("Se interrumpio la seleccion de integrantes.");
        }
    }
}
