#include "entrada.hpp"

#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace std;

int leer_entero(const string& mensaje, int minimo, int maximo) {
    string entrada;

    while (true) {
        cout << mensaje;
        if (!getline(cin, entrada)) {
            throw runtime_error("Se cerro la entrada de la terminal.");
        }

        istringstream lector(entrada);
        int numero;
        char sobrante;

        if ((lector >> numero) && !(lector >> sobrante) && numero >= minimo && numero <= maximo) {
            return numero;
        }

        cout << "Ingresa un numero entero entre " << minimo << " y " << maximo << ".\n";
    }
}
