#include <cerrno>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <ctime>
#include <utility>
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>

using namespace std;

// Retornar el año actual según el reloj del sistema.
int obtenerAnioActual() {
    time_t tiempoActual = time(NULL);
    tm* fechaActual = localtime(&tiempoActual);

    return fechaActual->tm_year + 1900;
}

const int MAX_REGISTROS = 100;
const int MAX_EJEMPLARES = 1000;
const int ANIO_ACTUAL = obtenerAnioActual();
const char ARCHIVO_DATOS[] = "biblioteca.txt";
const char ENCABEZADO_DATOS[] = "BIBLIOTECA 1";

// ============================================================
// Lectura y validación de entradas
// ============================================================

// Verificar si todavía se puede leer de la entrada estándar.
bool entradaDisponible() {
    return ! cin.fail();
}

// Quitar los espacios al inicio y al final de un texto.
string recortarEspacios(const string& texto) {
    string resultado = "";
    size_t inicio = texto.find_first_not_of(" \t\r\n");

    if (inicio != string::npos) {
        size_t fin = texto.find_last_not_of(" \t\r\n");
        resultado = texto.substr(inicio, fin - inicio + 1);
    }

    return resultado;
}

// Leer una línea completa para aceptar textos con espacios.
// Si la entrada ya terminó, devolver un texto vacío sin mostrar el mensaje.
string leerTexto(const string& mensaje) {
    string texto = "";

    if (entradaDisponible()) {
        cout << mensaje;
        getline(cin, texto);
    }

    return recortarEspacios(texto);
}

// Solicitar un texto hasta que el usuario no deje el campo vacío.
string leerCampoNoVacio(const string& mensaje, const string& nombreCampo) {
    string texto = "";
    bool valido = false;

    while (! valido && entradaDisponible()) {
        texto = leerTexto(mensaje);

        if (! texto.empty()) {
            valido = true;
        } else if (entradaDisponible()) {
            cout << "[Error]: " << nombreCampo << " no puede quedar vacío.\n";
        }
    }

    return texto;
}

// Verificar que la cadena no esté vacía y contenga solamente dígitos.
bool esNumeroNatural(const string& texto) {
    bool resultado = ! texto.empty();
    size_t i = 0;

    while (resultado && i < texto.length()) {
        if (texto[i] < '0' || texto[i] > '9') {
            resultado = false;
        }

        i++;
    }

    return resultado;
}

// Convertir una cadena de dígitos a entero evitando desbordamientos.
// Retornar false si el texto no es un número natural o no cabe en un int.
bool convertirAEntero(const string& texto, int& numero) {
    bool valido = esNumeroNatural(texto);
    long long valor = 0;
    size_t i = 0;

    while (valido && i < texto.length()) {
        valor = valor * 10 + (texto[i] - '0');

        if (valor > numeric_limits<int>::max()) {
            valido = false;
        }

        i++;
    }

    if (valido) {
        numero = static_cast<int>(valor);
    }

    return valido;
}

// Solicitar un número entero hasta que esté entre minimo y maximo.
int leerEnteroEnRango(
    const string& mensaje,
    const string& nombreCampo,
    int minimo,
    int maximo
) {
    int numero = 0;
    bool valido = false;

    while (! valido && entradaDisponible()) {
        string entrada = leerTexto(mensaje);

        if (entradaDisponible()) {
            if (! esNumeroNatural(entrada)) {
                cout << "[Error]: " << nombreCampo
                     << " debe escribirse utilizando solamente números.\n";
            } else if (! convertirAEntero(entrada, numero) ||
                       numero < minimo || numero > maximo) {
                cout << "[Error]: " << nombreCampo << " debe estar entre "
                     << minimo << " y " << maximo << ".\n";
            } else {
                valido = true;
            }
        }
    }

    return numero;
}

// Solicitar una categoría válida y devolver su texto correspondiente.
string leerCategoria() {
    string categoria = "";

    while (categoria.empty() && entradaDisponible()) {
        cout << "Seleccione la categoría:\n"
             << "1. Literatura\n"
             << "2. Ciencias\n"
             << "3. Informática\n"
             << "4. Sociales\n"
             << "5. Otra\n";

        string opcion = leerTexto("Ingrese un número del 1 al 5: ");

        if (opcion == "1") {
            categoria = "Literatura";
        } else if (opcion == "2") {
            categoria = "Ciencias";
        } else if (opcion == "3") {
            categoria = "Informática";
        } else if (opcion == "4") {
            categoria = "Sociales";
        } else if (opcion == "5") {
            categoria = "Otra";
        } else if (entradaDisponible()) {
            cout << "[Error]: elija una categoría válida ingresando un número del 1 al 5.\n";
        }
    }

    return categoria;
}

// Convertir la entrada de un menú en un carácter de opción.
// Solo se acepta una opción de un carácter; cualquier otra entrada es '0'.
char obtenerOpcion(const string& entrada) {
    char opcion = '0';

    if (entrada.length() == 1) {
        opcion = entrada[0];
    }

    return opcion;
}

// Pedir una respuesta S/N y devolver true si el usuario confirma.
bool leerConfirmacion(const string& mensaje) {
    bool confirmado = false;
    bool valido = false;

    while (! valido && entradaDisponible()) {
        string respuesta = leerTexto(mensaje);

        if (respuesta == "S" || respuesta == "s") {
            confirmado = true;
            valido = true;
        } else if (respuesta == "N" || respuesta == "n") {
            valido = true;
        } else if (entradaDisponible()) {
            cout << "[Error]: responda S para sí o N para no.\n";
        }
    }

    return confirmado;
}

// ============================================================
// Búsquedas
// ============================================================

// Devolver la posición de un valor dentro de un arreglo, o -1 si no existe.
// Se usa para buscar libros por código y estudiantes por carné.
int buscarPosicion(
    const string valores[],
    int cantidad,
    const string& valorBuscado
) {
    int posicion = -1;
    int i = 0;

    while (i < cantidad && posicion == -1) {
        if (valores[i] == valorBuscado) {
            posicion = i;
        }

        i++;
    }

    return posicion;
}

// Devolver la posición del préstamo activo de ese estudiante y libro, o -1.
int buscarPrestamo(
    const string carnesPrestamo[],
    const string codigosPrestamo[],
    int cantidadPrestamos,
    const string& carne,
    const string& codigo
) {
    int posicion = -1;
    int i = 0;

    while (i < cantidadPrestamos && posicion == -1) {
        if (carnesPrestamo[i] == carne &&
            codigosPrestamo[i] == codigo) {
            posicion = i;
        }

        i++;
    }

    return posicion;
}

// Buscar una clave en la sección correspondiente del archivo de texto.
// La posición coincide con el orden de los registros cargados al iniciar.
int buscarEnArchivo(
    char tipoBuscado,
    int cantidad,
    const string& claveBuscada,
    const string& codigoBuscado = "",
    istringstream* registroEncontrado = nullptr
) {
    if (cantidad == 0) {
        return -1;
    }

    ifstream archivo(ARCHIVO_DATOS);
    string linea;
    if (! getline(archivo, linea) || linea != ENCABEZADO_DATOS) {
        throw ios_base::failure("No se pudo leer biblioteca.txt.");
    }

    int posicion = 0;
    while (posicion < cantidad && getline(archivo, linea)) {
        istringstream registro(linea);
        char tipo;
        registro >> tipo;
        if (registro && tipo == tipoBuscado) {
            string clave;
            string codigo;
            registro >> quoted(clave);
            if (tipo == 'P') {
                registro >> quoted(codigo);
            }
            if (! registro) {
                throw ios_base::failure("Hay un registro incompleto en biblioteca.txt.");
            }
            if (clave == claveBuscada && codigo == codigoBuscado) {
                if (registroEncontrado != nullptr) {
                    *registroEncontrado = std::move(registro);
                }
                return posicion;
            }
            posicion++;
        }
    }

    if (archivo.bad() || posicion != cantidad) {
        throw ios_base::failure("No se pudo completar la búsqueda en biblioteca.txt.");
    }
    return -1;
}

// ============================================================
// Registro
// ============================================================

// Pedir un valor nuevo (código o carné) hasta que no esté repetido.
string leerValorUnico(
    char tipoRegistro,
    int cantidad,
    const string& mensaje,
    const string& nombreCampo,
    const string& mensajeRepetido
) {
    string valor = "";
    bool valido = false;

    while (! valido && entradaDisponible()) {
        valor = leerCampoNoVacio(mensaje, nombreCampo);

        if (entradaDisponible()) {
            if (buscarEnArchivo(tipoRegistro, cantidad, valor) != -1) {
                cout << "[Error]: " << mensajeRepetido << '\n';
            } else {
                valido = true;
            }
        }
    }

    return valor;
}

// Registrar un libro en los arreglos paralelos.
void registrarLibro(
    string codigosLibro[],
    string titulosLibro[],
    string autoresLibro[],
    int aniosPublicacion[],
    string categoriasLibro[],
    int ejemplaresLibro[],
    unsigned long long prestamosPorLibro[],
    int& cantidadLibros
) {
    if (cantidadLibros >= MAX_REGISTROS) {
        cout << "[Error]: no hay espacio para registrar más libros.\n";
    } else {
        int posicion = cantidadLibros;

        cout << "\n=== REGISTRO DE NUEVO LIBRO ===\n";

        codigosLibro[posicion] = leerValorUnico(
            'L',
            cantidadLibros,
            "Ingrese el código del libro: ",
            "El código",
            "ya existe un libro con ese código."
        );
        titulosLibro[posicion] = leerCampoNoVacio("Ingrese el título: ", "El título");
        autoresLibro[posicion] = leerCampoNoVacio("Ingrese el autor: ", "El autor");

        aniosPublicacion[posicion] = leerEnteroEnRango(
            "Ingrese el año de publicación: ",
            "El año de publicación",
            1,
            ANIO_ACTUAL
        );
        categoriasLibro[posicion] = leerCategoria();
        ejemplaresLibro[posicion] = leerEnteroEnRango(
            "Ingrese la cantidad de ejemplares: ",
            "La cantidad de ejemplares",
            1,
            MAX_EJEMPLARES
        );

        // Solo se confirma el registro si se completaron todos los datos.
        if (entradaDisponible()) {
            prestamosPorLibro[posicion] = 0;
            cantidadLibros++;
        }
    }
}

// Registrar un estudiante en los arreglos paralelos.
void registrarEstudiante(
    string carnesEstudiante[],
    string nombresEstudiante[],
    string apellidosEstudiante[],
    int& cantidadEstudiantes
) {
    if (cantidadEstudiantes >= MAX_REGISTROS) {
        cout << "[Error]: no hay espacio para registrar más estudiantes.\n";
    } else {
        int posicion = cantidadEstudiantes;

        cout << "\n=== REGISTRO DE NUEVO ESTUDIANTE ===\n";

        carnesEstudiante[posicion] = leerValorUnico(
            'E',
            cantidadEstudiantes,
            "Ingrese el carné del estudiante: ",
            "El carné",
            "ya existe un estudiante con ese carné."
        );
        nombresEstudiante[posicion] = leerCampoNoVacio("Ingrese los nombres: ", "Los nombres");
        apellidosEstudiante[posicion] = leerCampoNoVacio("Ingrese los apellidos: ", "Los apellidos");

        // Solo se confirma el registro si se completaron todos los datos.
        if (entradaDisponible()) {
            cantidadEstudiantes++;
        }
    }
}

// ============================================================
// Consultas
// ============================================================

// Mostrar la información de un libro específico.
void mostrarLibro(
    const string& codigo,
    const string& titulo,
    const string& autor,
    int anio,
    const string& categoria,
    int ejemplares,
    int posicion
) {
    cout << "Libro número " << posicion + 1 << '\n'
         << "Código: " << codigo << '\n'
         << "Título: " << titulo << '\n'
         << "Autor: " << autor << '\n'
         << "Año de publicación: " << anio << '\n'
         << "Categoría: " << categoria << '\n'
         << "Ejemplares disponibles: " << ejemplares << '\n'
         << "--------------------------------\n";
}

// Buscar un libro por código y mostrar su información.
void buscarLibro(int cantidadLibros, bool avisarSinEjemplares) {
    if (cantidadLibros == 0) {
        cout << "No hay libros registrados.\n";
    } else {
        string codigoBuscado = leerCampoNoVacio(
            "Ingrese el código del libro que desea buscar: ",
            "El código"
        );

        if (entradaDisponible()) {
            istringstream registro;
            int posicion = buscarEnArchivo('L', cantidadLibros, codigoBuscado, "", &registro);

            if (posicion != -1) {
                string titulo, autor, categoria;
                int anio, ejemplares;
                if (! (registro >> quoted(titulo) >> quoted(autor) >> anio >> quoted(categoria) >> ejemplares)) {
                    throw ios_base::failure("Hay un libro incompleto en biblioteca.txt.");
                }
                mostrarLibro(codigoBuscado, titulo, autor, anio, categoria, ejemplares, posicion);

                if (avisarSinEjemplares && ejemplares == 0) {
                    cout << "No hay ejemplares disponibles para este libro.\n";
                }
            } else {
                cout << "[Error]: no existe un libro con ese código.\n";
            }
        }
    }
}

// Mostrar todos los libros o buscar un libro por código.
void consultarLibros(
    const string codigosLibro[],
    const string titulosLibro[],
    const string autoresLibro[],
    const int aniosPublicacion[],
    const string categoriasLibro[],
    const int ejemplaresLibro[],
    int cantidadLibros
) {
    if (cantidadLibros == 0) {
        cout << "No hay libros registrados.\n";
    } else {
        char opcionConsulta;

        do {
            cout << "\n=== CONSULTA DE LIBROS ===\n"
                 << "1. Ver todos los libros\n"
                 << "2. Buscar libro por código\n"
                 << "3. Regresar al menú principal\n";

            opcionConsulta = obtenerOpcion(leerTexto("Ingrese una opción: "));

            if (entradaDisponible()) {
                switch (opcionConsulta) {
                    case '1':
                        cout << "===== LIBROS REGISTRADOS =====\n";

                        for (int i = 0; i < cantidadLibros; i++) {
                            mostrarLibro(
                                codigosLibro[i],
                                titulosLibro[i],
                                autoresLibro[i],
                                aniosPublicacion[i],
                                categoriasLibro[i],
                                ejemplaresLibro[i],
                                i
                            );
                        }
                        break;

                    case '2':
                        buscarLibro(cantidadLibros, false);
                        break;

                    case '3':
                        break;

                    default:
                        cout << "[Error]: elija una opción válida del 1 al 3.\n";
                        break;
                }
            }
        } while (opcionConsulta != '3' && entradaDisponible());
    }
}

// Mostrar la información de un estudiante específico.
void mostrarEstudiante(
    const string& carne,
    const string& nombres,
    const string& apellidos,
    int posicion
) {
    cout << "Estudiante número " << posicion + 1 << '\n'
         << "Carné: " << carne << '\n'
         << "Nombres: " << nombres << '\n'
         << "Apellidos: " << apellidos << '\n'
         << "-----------------------------------\n";
}

// Mostrar todos los estudiantes o buscar un estudiante por carné.
void consultarEstudiantes(
    const string carnesEstudiante[],
    const string nombresEstudiante[],
    const string apellidosEstudiante[],
    int cantidadEstudiantes
) {
    if (cantidadEstudiantes == 0) {
        cout << "No hay estudiantes registrados.\n";
    } else {
        char opcionConsulta;

        do {
            cout << "\n=== CONSULTA DE ESTUDIANTES ===\n"
                 << "1. Ver todos los estudiantes\n"
                 << "2. Buscar estudiante por carné\n"
                 << "3. Regresar al menú principal\n";

            opcionConsulta = obtenerOpcion(leerTexto("Ingrese una opción: "));

            if (entradaDisponible()) {
                switch (opcionConsulta) {
                    case '1':
                        cout << "===== ESTUDIANTES REGISTRADOS =====\n";

                        for (int i = 0; i < cantidadEstudiantes; i++) {
                            mostrarEstudiante(
                                carnesEstudiante[i],
                                nombresEstudiante[i],
                                apellidosEstudiante[i],
                                i
                            );
                        }
                        break;

                    case '2': {
                        string carneBuscado = leerCampoNoVacio(
                            "Ingrese el carné del estudiante que desea buscar: ",
                            "El carné"
                        );

                        if (entradaDisponible()) {
                            istringstream registro;
                            int posicion = buscarEnArchivo('E', cantidadEstudiantes, carneBuscado, "", &registro);

                            if (posicion != -1) {
                                string nombres, apellidos;
                                if (! (registro >> quoted(nombres) >> quoted(apellidos))) {
                                    throw ios_base::failure("Hay un estudiante incompleto en biblioteca.txt.");
                                }
                                mostrarEstudiante(carneBuscado, nombres, apellidos, posicion);
                            } else {
                                cout << "[Error]: no existe un estudiante con ese carné.\n";
                            }
                        }
                        break;
                    }

                    case '3':
                        break;

                    default:
                        cout << "[Error]: elija una opción válida del 1 al 3.\n";
                        break;
                }
            }
        } while (opcionConsulta != '3' && entradaDisponible());
    }
}

// Mostrar los préstamos activos con los datos del estudiante y del libro.
void consultarPrestamos(
    const string codigosLibro[],
    const string titulosLibro[],
    int cantidadLibros,
    const string carnesEstudiante[],
    const string nombresEstudiante[],
    const string apellidosEstudiante[],
    int cantidadEstudiantes,
    const string carnesPrestamo[],
    const string codigosPrestamo[],
    int cantidadPrestamos
) {
    if (cantidadPrestamos == 0) {
        cout << "No hay préstamos activos.\n";
    } else {
        cout << "\n===== PRÉSTAMOS ACTIVOS (" << cantidadPrestamos << ") =====\n";

        for (int i = 0; i < cantidadPrestamos; i++) {
            int indiceEstudiante = buscarPosicion(carnesEstudiante, cantidadEstudiantes, carnesPrestamo[i]);
            int indiceLibro = buscarPosicion(codigosLibro, cantidadLibros, codigosPrestamo[i]);

            cout << "Préstamo número " << i + 1 << '\n'
                 << "Estudiante: " << carnesPrestamo[i] << " - "
                 << nombresEstudiante[indiceEstudiante] << ' '
                 << apellidosEstudiante[indiceEstudiante] << '\n'
                 << "Libro: " << codigosPrestamo[i] << " - "
                 << titulosLibro[indiceLibro] << '\n'
                 << "--------------------------------\n";
        }
    }
}

// ============================================================
// Préstamos y devoluciones
// ============================================================

// Pedir un carné, buscar al estudiante y mostrar su nombre.
// Devolver su posición, o -1 si no existe o si terminó la entrada.
int seleccionarEstudiante(
    const string nombresEstudiante[],
    const string apellidosEstudiante[],
    int cantidadEstudiantes
) {
    int posicion = -1;

    string carne = leerCampoNoVacio(
        "Ingrese el carné del estudiante: ",
        "El carné"
    );

    if (entradaDisponible()) {
        posicion = buscarEnArchivo('E', cantidadEstudiantes, carne);

        if (posicion == -1) {
            cout << "[Error]: no existe un estudiante con ese carné.\n";
        } else {
            cout << "Estudiante: " << nombresEstudiante[posicion] << ' '
                 << apellidosEstudiante[posicion] << '\n';
        }
    }

    return posicion;
}

// Pedir un código, buscar el libro y mostrar su título y existencias.
// Devolver su posición, o -1 si no existe o si terminó la entrada.
int seleccionarLibro(
    const string titulosLibro[],
    const string autoresLibro[],
    const int ejemplaresLibro[],
    int cantidadLibros
) {
    int posicion = -1;

    string codigo = leerCampoNoVacio(
        "Ingrese el código del libro: ",
        "El código"
    );

    if (entradaDisponible()) {
        posicion = buscarEnArchivo('L', cantidadLibros, codigo);

        if (posicion == -1) {
            cout << "[Error]: no existe un libro con ese código.\n";
        } else {
            cout << "Libro: " << titulosLibro[posicion] << " - "
                 << autoresLibro[posicion]
                 << " (ejemplares disponibles: " << ejemplaresLibro[posicion] << ")\n";
        }
    }

    return posicion;
}

// Agregar un préstamo activo al final de los arreglos de préstamos.
void agregarPrestamo(
    string carnesPrestamo[],
    string codigosPrestamo[],
    int& cantidadPrestamos,
    const string& carne,
    const string& codigo
) {
    carnesPrestamo[cantidadPrestamos] = carne;
    codigosPrestamo[cantidadPrestamos] = codigo;
    cantidadPrestamos++;
}

// Eliminar un préstamo activo moviendo los registros posteriores una posición.
void eliminarPrestamo(
    string carnesPrestamo[],
    string codigosPrestamo[],
    int& cantidadPrestamos,
    int posicion
) {
    for (int i = posicion; i < cantidadPrestamos - 1; i++) {
        carnesPrestamo[i] = carnesPrestamo[i + 1];
        codigosPrestamo[i] = codigosPrestamo[i + 1];
    }

    cantidadPrestamos--;
}

// Prestar un libro a un estudiante si hay ejemplares disponibles.
// Buscar al estudiante y al libro, mostrar sus datos y pedir confirmación.
// Un estudiante no puede tener dos ejemplares del mismo libro a la vez.
void registrarPrestamo(
    const string codigosLibro[],
    const string titulosLibro[],
    const string autoresLibro[],
    int ejemplaresLibro[],
    unsigned long long prestamosPorLibro[],
    int cantidadLibros,
    const string carnesEstudiante[],
    const string nombresEstudiante[],
    const string apellidosEstudiante[],
    int cantidadEstudiantes,
    string carnesPrestamo[],
    string codigosPrestamo[],
    int& cantidadPrestamos
) {
    cout << "\n=== PRÉSTAMO DE LIBRO ===\n";

    if (cantidadEstudiantes == 0) {
        cout << "[Error]: no hay estudiantes registrados para realizar préstamos.\n";
    } else if (cantidadLibros == 0) {
        cout << "[Error]: no hay libros registrados para realizar préstamos.\n";
    } else {
        int indiceLibro = -1;
        int indiceEstudiante = seleccionarEstudiante(
            nombresEstudiante,
            apellidosEstudiante,
            cantidadEstudiantes
        );

        if (indiceEstudiante != -1) {
            indiceLibro = seleccionarLibro(
                titulosLibro,
                autoresLibro,
                ejemplaresLibro,
                cantidadLibros
            );
        }

        if (indiceLibro != -1) {
            int prestamoExistente = buscarEnArchivo(
                'P',
                cantidadPrestamos,
                carnesEstudiante[indiceEstudiante],
                codigosLibro[indiceLibro]
            );

            if (prestamoExistente != -1) {
                cout << "[Error]: el estudiante ya tiene prestado un ejemplar de este libro.\n";
            } else if (ejemplaresLibro[indiceLibro] <= 0) {
                cout << "[Error]: no es posible realizar el préstamo porque no hay ejemplares disponibles.\n";
            } else if (cantidadPrestamos >= MAX_REGISTROS) {
                cout << "[Error]: no hay espacio para registrar más préstamos activos.\n";
            } else if (prestamosPorLibro[indiceLibro] == numeric_limits<unsigned long long>::max()) {
                cout << "[Error]: se alcanzó el máximo de préstamos acumulados para este libro.\n";
            } else if (leerConfirmacion("¿Confirmar el préstamo? (S/N): ")) {
                agregarPrestamo(
                    carnesPrestamo,
                    codigosPrestamo,
                    cantidadPrestamos,
                    carnesEstudiante[indiceEstudiante],
                    codigosLibro[indiceLibro]
                );
                ejemplaresLibro[indiceLibro]--;
                prestamosPorLibro[indiceLibro]++;
            } else if (entradaDisponible()) {
                cout << "Préstamo cancelado.\n";
            }
        }
    }
}

// Registrar la devolución de un libro prestado.
// Buscar al estudiante, al libro y el préstamo activo, y pedir confirmación.
void devolverLibro(
    const string codigosLibro[],
    const string titulosLibro[],
    const string autoresLibro[],
    int ejemplaresLibro[],
    int cantidadLibros,
    const string carnesEstudiante[],
    const string nombresEstudiante[],
    const string apellidosEstudiante[],
    int cantidadEstudiantes,
    string carnesPrestamo[],
    string codigosPrestamo[],
    int& cantidadPrestamos
) {
    cout << "\n=== DEVOLUCIÓN DE LIBRO ===\n";

    if (cantidadPrestamos == 0) {
        cout << "[Error]: no hay préstamos activos para devolver.\n";
    } else {
        int indiceLibro = -1;
        int indiceEstudiante = seleccionarEstudiante(
            nombresEstudiante,
            apellidosEstudiante,
            cantidadEstudiantes
        );

        if (indiceEstudiante != -1) {
            indiceLibro = seleccionarLibro(
                titulosLibro,
                autoresLibro,
                ejemplaresLibro,
                cantidadLibros
            );
        }

        if (indiceLibro != -1) {
            int indicePrestamo = buscarEnArchivo(
                'P',
                cantidadPrestamos,
                carnesEstudiante[indiceEstudiante],
                codigosLibro[indiceLibro]
            );

            if (indicePrestamo == -1) {
                cout << "[Error]: no existe un préstamo activo de ese libro para ese estudiante.\n";
            } else if (leerConfirmacion("¿Confirmar la devolución? (S/N): ")) {
                eliminarPrestamo(
                    carnesPrestamo,
                    codigosPrestamo,
                    cantidadPrestamos,
                    indicePrestamo
                );
                ejemplaresLibro[indiceLibro]++;
            } else if (entradaDisponible()) {
                cout << "Devolución cancelada.\n";
            }
        }
    }
}

// ============================================================
// Reportes
// ============================================================

// Mostrar los libros que tienen cero ejemplares disponibles.
void reporteLibrosSinExistencias(
    const string codigosLibro[],
    const string titulosLibro[],
    const string autoresLibro[],
    const int aniosPublicacion[],
    const string categoriasLibro[],
    const int ejemplaresLibro[],
    int cantidadLibros
) {
    cout << "\n===== LIBROS SIN EXISTENCIAS =====\n";

    if (cantidadLibros == 0) {
        cout << "No hay libros registrados.\n";
    } else {
        bool hayLibrosSinExistencias = false;

        for (int i = 0; i < cantidadLibros; i++) {
            if (ejemplaresLibro[i] == 0) {
                mostrarLibro(
                    codigosLibro[i],
                    titulosLibro[i],
                    autoresLibro[i],
                    aniosPublicacion[i],
                    categoriasLibro[i],
                    ejemplaresLibro[i],
                    i
                );
                hayLibrosSinExistencias = true;
            }
        }

        if (! hayLibrosSinExistencias) {
            cout << "Todos los libros tienen ejemplares disponibles.\n";
        }
    }
}

// Ordenar los índices por préstamos acumulados y conservar el orden de registro en los empates.
void reporteLibrosMasPrestados(
    const string codigosLibro[],
    const string titulosLibro[],
    const unsigned long long prestamosPorLibro[],
    int cantidadLibros
) {
    int indicesLibros[MAX_REGISTROS];
    int cantidadLibrosPrestados = 0;

    for (int i = 0; i < cantidadLibros; i++) {
        if (prestamosPorLibro[i] > 0) {
            indicesLibros[cantidadLibrosPrestados] = i;
            cantidadLibrosPrestados++;
        }
    }

    // Ordenar por inserción usando los índices de los libros.
    for (int i = 1; i < cantidadLibrosPrestados; i++) {
        int indiceLibro = indicesLibros[i];
        int posicion = i;

        while (posicion > 0 &&
               prestamosPorLibro[indicesLibros[posicion - 1]] < prestamosPorLibro[indiceLibro]) {
            indicesLibros[posicion] = indicesLibros[posicion - 1];
            posicion--;
        }

        indicesLibros[posicion] = indiceLibro;
    }

    cout << "\n===== LIBROS MÁS PRESTADOS =====\n";

    if (cantidadLibrosPrestados == 0) {
        cout << "No se han realizado préstamos.\n";
    } else {
        for (int i = 0; i < cantidadLibrosPrestados; i++) {
            int indiceLibro = indicesLibros[i];

            cout << "Código: " << codigosLibro[indiceLibro] << '\n'
                 << "Título: " << titulosLibro[indiceLibro] << '\n'
                 << "Préstamos acumulados: " << prestamosPorLibro[indiceLibro] << '\n'
                 << "--------------------------------\n";
        }
    }
}

// Contar los títulos registrados en cada categoría y mostrar el total.
void reporteLibrosPorCategoria(
    const string categoriasLibro[],
    int cantidadLibros
) {
    const int cantidadCategorias = 5;
    const string categorias[cantidadCategorias] = {
        "Literatura", "Ciencias", "Informática", "Sociales", "Otra"
    };
    int librosPorCategoria[cantidadCategorias] = {0};

    for (int i = 0; i < cantidadLibros; i++) {
        int posicion = buscarPosicion(categorias, cantidadCategorias, categoriasLibro[i]);

        if (posicion != -1) {
            librosPorCategoria[posicion]++;
        }
    }

    cout << "\n===== LIBROS POR CATEGORÍA =====\n";

    for (int i = 0; i < cantidadCategorias; i++) {
        cout << categorias[i] << ": " << librosPorCategoria[i] << '\n';
    }

    cout << "Total de títulos registrados: " << cantidadLibros << '\n';
}

// Mostrar el total de estudiantes registrados.
void reporteEstudiantesRegistrados(int cantidadEstudiantes) {
    cout << "\n===== ESTUDIANTES REGISTRADOS =====\n"
         << "Total de estudiantes registrados: " << cantidadEstudiantes << '\n';
}

// Contar una vez a cada estudiante que tenga algún préstamo activo.
void reporteUsuariosConPrestamosActivos(
    const string carnesEstudiante[],
    int cantidadEstudiantes,
    const string carnesPrestamo[],
    int cantidadPrestamos
) {
    int cantidadUsuarios = 0;

    for (int i = 0; i < cantidadEstudiantes; i++) {
        int posicion = 0;

        while (posicion < cantidadPrestamos && carnesEstudiante[i] != carnesPrestamo[posicion]) {
            posicion++;
        }

        if (posicion < cantidadPrestamos) {
            cantidadUsuarios++;
        }
    }

    cout << "\n===== USUARIOS CON PRÉSTAMOS ACTIVOS =====\n"
         << "Total de estudiantes con préstamos activos: " << cantidadUsuarios << '\n';
}

// Mostrar el submenú y ejecutar el reporte seleccionado.
void mostrarReportes(
    const string codigosLibro[],
    const string titulosLibro[],
    const string autoresLibro[],
    const int aniosPublicacion[],
    const string categoriasLibro[],
    const int ejemplaresLibro[],
    const unsigned long long prestamosPorLibro[],
    int cantidadLibros,
    const string carnesEstudiante[],
    const string nombresEstudiante[],
    const string apellidosEstudiante[],
    int cantidadEstudiantes,
    const string carnesPrestamo[],
    const string codigosPrestamo[],
    int cantidadPrestamos
) {
    char opcionReporte;

    do {
        cout << "\n=== REPORTES ===\n"
             << "1. Ver libros con cero existencias\n"
             << "2. Ver libros más prestados\n"
             << "3. Cantidad de libros por categoría\n"
             << "4. Cantidad de estudiantes registrados\n"
             << "5. Cantidad de usuarios con préstamos activos\n"
             << "6. Ver préstamos activos\n"
             << "7. Regresar al menú principal\n";

        opcionReporte = obtenerOpcion(leerTexto("Ingrese una opción: "));

        if (entradaDisponible()) {
            switch (opcionReporte) {
                case '1':
                    reporteLibrosSinExistencias(
                        codigosLibro,
                        titulosLibro,
                        autoresLibro,
                        aniosPublicacion,
                        categoriasLibro,
                        ejemplaresLibro,
                        cantidadLibros
                    );
                    break;

                case '2':
                    reporteLibrosMasPrestados(
                        codigosLibro,
                        titulosLibro,
                        prestamosPorLibro,
                        cantidadLibros
                    );
                    break;

                case '3':
                    reporteLibrosPorCategoria(categoriasLibro, cantidadLibros);
                    break;

                case '4':
                    reporteEstudiantesRegistrados(cantidadEstudiantes);
                    break;

                case '5':
                    reporteUsuariosConPrestamosActivos(
                        carnesEstudiante,
                        cantidadEstudiantes,
                        carnesPrestamo,
                        cantidadPrestamos
                    );
                    break;

                case '6':
                    consultarPrestamos(
                        codigosLibro,
                        titulosLibro,
                        cantidadLibros,
                        carnesEstudiante,
                        nombresEstudiante,
                        apellidosEstudiante,
                        cantidadEstudiantes,
                        carnesPrestamo,
                        codigosPrestamo,
                        cantidadPrestamos
                    );
                    break;

                case '7':
                    break;

                default:
                    cout << "[Error]: elija una opción válida del 1 al 7.\n";
                    break;
            }
        }
    } while (opcionReporte != '7' && entradaDisponible());
}

// ============================================================
// Persistencia
// ============================================================

struct DatosBiblioteca {
    string codigosLibro[MAX_REGISTROS];
    string titulosLibro[MAX_REGISTROS];
    string autoresLibro[MAX_REGISTROS];
    int aniosPublicacion[MAX_REGISTROS];
    string categoriasLibro[MAX_REGISTROS];
    int ejemplaresLibro[MAX_REGISTROS];
    unsigned long long prestamosPorLibro[MAX_REGISTROS];

    string carnesEstudiante[MAX_REGISTROS];
    string nombresEstudiante[MAX_REGISTROS];
    string apellidosEstudiante[MAX_REGISTROS];

    string carnesPrestamo[MAX_REGISTROS];
    string codigosPrestamo[MAX_REGISTROS];

    int cantidadLibros = 0;
    int cantidadEstudiantes = 0;
    int cantidadPrestamos = 0;
};

// Mantener un bloqueo separado del archivo reemplazado durante el guardado.
class BloqueoBiblioteca {
public:
    BloqueoBiblioteca() : descriptor(open("biblioteca.txt.lock", O_CREAT | O_RDWR, 0600)) {}
    BloqueoBiblioteca(const BloqueoBiblioteca&) = delete;
    BloqueoBiblioteca& operator=(const BloqueoBiblioteca&) = delete;

    ~BloqueoBiblioteca() {
        if (descriptor != -1) {
            close(descriptor);
        }
    }

    bool adquirir() const {
        return descriptor != -1 && flock(descriptor, LOCK_EX | LOCK_NB) == 0;
    }

private:
    int descriptor;
};

// Cargar los registros en el orden de escritura y verificar sus referencias.
bool cargarDatos(DatosBiblioteca& datos) {
    errno = 0;
    ifstream archivo(ARCHIVO_DATOS);
    if (! archivo.is_open()) {
        return errno == ENOENT;
    }

    string linea;
    if (! getline(archivo, linea) || linea != ENCABEZADO_DATOS) {
        return false;
    }

    int prestamosActivos[MAX_REGISTROS] = {};
    while (getline(archivo, linea)) {
        istringstream registro(linea);
        char tipo = '\0';
        registro >> tipo;

        if (tipo == 'L' && datos.cantidadLibros < MAX_REGISTROS) {
            int i = datos.cantidadLibros;
            registro >> quoted(datos.codigosLibro[i]) >> quoted(datos.titulosLibro[i])
                     >> quoted(datos.autoresLibro[i]) >> datos.aniosPublicacion[i]
                     >> quoted(datos.categoriasLibro[i]) >> datos.ejemplaresLibro[i] >> ws;
            if (registro.peek() == '-') {
                return false;
            }
            registro >> datos.prestamosPorLibro[i];
            if (! registro || datos.codigosLibro[i].empty() || datos.titulosLibro[i].empty() ||
                datos.autoresLibro[i].empty() || datos.categoriasLibro[i].empty() ||
                datos.aniosPublicacion[i] < 1 || datos.ejemplaresLibro[i] < 0 ||
                datos.ejemplaresLibro[i] > MAX_EJEMPLARES ||
                buscarPosicion(datos.codigosLibro, i, datos.codigosLibro[i]) != -1) {
                return false;
            }
            datos.cantidadLibros++;
        } else if (tipo == 'E' && datos.cantidadEstudiantes < MAX_REGISTROS) {
            int i = datos.cantidadEstudiantes;
            registro >> quoted(datos.carnesEstudiante[i]) >> quoted(datos.nombresEstudiante[i])
                     >> quoted(datos.apellidosEstudiante[i]);
            if (! registro || datos.carnesEstudiante[i].empty() ||
                datos.nombresEstudiante[i].empty() || datos.apellidosEstudiante[i].empty() ||
                buscarPosicion(datos.carnesEstudiante, i, datos.carnesEstudiante[i]) != -1) {
                return false;
            }
            datos.cantidadEstudiantes++;
        } else if (tipo == 'P' && datos.cantidadPrestamos < MAX_REGISTROS) {
            int i = datos.cantidadPrestamos;
            registro >> quoted(datos.carnesPrestamo[i]) >> quoted(datos.codigosPrestamo[i]);
            if (! registro) {
                return false;
            }
            int libro = buscarPosicion(datos.codigosLibro, datos.cantidadLibros, datos.codigosPrestamo[i]);
            int estudiante = buscarPosicion(
                datos.carnesEstudiante, datos.cantidadEstudiantes, datos.carnesPrestamo[i]
            );
            if (libro == -1 || estudiante == -1 ||
                buscarPrestamo(datos.carnesPrestamo, datos.codigosPrestamo, i,
                               datos.carnesPrestamo[i], datos.codigosPrestamo[i]) != -1) {
                return false;
            }
            prestamosActivos[libro]++;
            if (datos.ejemplaresLibro[libro] + prestamosActivos[libro] > MAX_EJEMPLARES ||
                datos.prestamosPorLibro[libro] < static_cast<unsigned long long>(prestamosActivos[libro])) {
                return false;
            }
            datos.cantidadPrestamos++;
        } else {
            return false;
        }

        registro >> ws;
        if (! registro.eof()) {
            return false;
        }
    }

    return archivo.eof() && ! archivo.bad();
}

// Escribir el estado completo antes de reemplazar el archivo anterior.
bool guardarDatos(const DatosBiblioteca& datos) {
    const string temporal = string(ARCHIVO_DATOS) + ".tmp";
    ofstream archivo(temporal);
    if (! archivo) {
        return false;
    }

    archivo << ENCABEZADO_DATOS << '\n';
    for (int i = 0; i < datos.cantidadLibros; i++) {
        archivo << "L " << quoted(datos.codigosLibro[i]) << ' ' << quoted(datos.titulosLibro[i])
                << ' ' << quoted(datos.autoresLibro[i]) << ' ' << datos.aniosPublicacion[i]
                << ' ' << quoted(datos.categoriasLibro[i]) << ' ' << datos.ejemplaresLibro[i]
                << ' ' << datos.prestamosPorLibro[i] << '\n';
    }
    for (int i = 0; i < datos.cantidadEstudiantes; i++) {
        archivo << "E " << quoted(datos.carnesEstudiante[i]) << ' ' << quoted(datos.nombresEstudiante[i])
                << ' ' << quoted(datos.apellidosEstudiante[i]) << '\n';
    }
    for (int i = 0; i < datos.cantidadPrestamos; i++) {
        archivo << "P " << quoted(datos.carnesPrestamo[i]) << ' ' << quoted(datos.codigosPrestamo[i]) << '\n';
    }

    archivo.close();
    if (! archivo || rename(temporal.c_str(), ARCHIVO_DATOS) != 0) {
        remove(temporal.c_str());
        return false;
    }
    return true;
}

// ============================================================
// Menú y programa principal
// ============================================================

// Mostrar las opciones del menú principal.
void mostrarMenu() {
    cout << "\n================================================================================\n"
         << "              SISTEMA DE GESTIÓN BIBLIOTECARIA\n"
         << "================================================================================\n"
         << "1.  Registrar libros\n"
         << "2.  Registrar estudiantes\n"
         << "3.  Consultar libros\n"
         << "4.  Consultar estudiantes\n"
         << "5.  Prestar libro\n"
         << "6.  Devolver libro\n"
         << "7.  Buscar libro\n"
         << "8.  Mostrar reportes\n"
         << "9.  Salir\n"
         << "================================================================================\n";
}

// Sistema de biblioteca
int main() try {
    BloqueoBiblioteca bloqueo;
    if (! bloqueo.adquirir()) {
        cerr << "[Error]: no se pudo bloquear biblioteca.txt. "
             << "Compruebe los permisos y cierre otras instancias.\n";
        return 1;
    }

    DatosBiblioteca datos;
    if (! cargarDatos(datos)) {
        cerr << "[Error]: no se pudo cargar biblioteca.txt. Compruebe su contenido y permisos.\n";
        return 1;
    }

    char opcion;
    do {
        mostrarMenu();

        opcion = obtenerOpcion(leerTexto("Seleccione una opción (1-9): "));

        if (entradaDisponible()) {
            const int librosAntes = datos.cantidadLibros;
            const int estudiantesAntes = datos.cantidadEstudiantes;
            const int prestamosAntes = datos.cantidadPrestamos;
            const char* confirmacion = nullptr;

            switch (opcion) {
                case '1':
                    registrarLibro(
                        datos.codigosLibro,
                        datos.titulosLibro,
                        datos.autoresLibro,
                        datos.aniosPublicacion,
                        datos.categoriasLibro,
                        datos.ejemplaresLibro,
                        datos.prestamosPorLibro,
                        datos.cantidadLibros
                    );
                    if (datos.cantidadLibros > librosAntes) {
                        confirmacion = "\n¡Libro registrado correctamente!\n";
                    }
                    break;

                case '2':
                    registrarEstudiante(
                        datos.carnesEstudiante,
                        datos.nombresEstudiante,
                        datos.apellidosEstudiante,
                        datos.cantidadEstudiantes
                    );
                    if (datos.cantidadEstudiantes > estudiantesAntes) {
                        confirmacion = "\n¡Estudiante registrado correctamente!\n";
                    }
                    break;

                case '3':
                    consultarLibros(
                        datos.codigosLibro,
                        datos.titulosLibro,
                        datos.autoresLibro,
                        datos.aniosPublicacion,
                        datos.categoriasLibro,
                        datos.ejemplaresLibro,
                        datos.cantidadLibros
                    );
                    break;

                case '4':
                    consultarEstudiantes(
                        datos.carnesEstudiante,
                        datos.nombresEstudiante,
                        datos.apellidosEstudiante,
                        datos.cantidadEstudiantes
                    );
                    break;

                case '5':
                    registrarPrestamo(
                        datos.codigosLibro,
                        datos.titulosLibro,
                        datos.autoresLibro,
                        datos.ejemplaresLibro,
                        datos.prestamosPorLibro,
                        datos.cantidadLibros,
                        datos.carnesEstudiante,
                        datos.nombresEstudiante,
                        datos.apellidosEstudiante,
                        datos.cantidadEstudiantes,
                        datos.carnesPrestamo,
                        datos.codigosPrestamo,
                        datos.cantidadPrestamos
                    );
                    if (datos.cantidadPrestamos > prestamosAntes) {
                        confirmacion = "¡Préstamo registrado correctamente!\n";
                    }
                    break;

                case '6':
                    devolverLibro(
                        datos.codigosLibro,
                        datos.titulosLibro,
                        datos.autoresLibro,
                        datos.ejemplaresLibro,
                        datos.cantidadLibros,
                        datos.carnesEstudiante,
                        datos.nombresEstudiante,
                        datos.apellidosEstudiante,
                        datos.cantidadEstudiantes,
                        datos.carnesPrestamo,
                        datos.codigosPrestamo,
                        datos.cantidadPrestamos
                    );
                    if (datos.cantidadPrestamos < prestamosAntes) {
                        confirmacion = "¡Libro devuelto correctamente!\n";
                    }
                    break;

                case '7':
                    buscarLibro(datos.cantidadLibros, true);
                    break;

                case '8':
                    mostrarReportes(
                        datos.codigosLibro,
                        datos.titulosLibro,
                        datos.autoresLibro,
                        datos.aniosPublicacion,
                        datos.categoriasLibro,
                        datos.ejemplaresLibro,
                        datos.prestamosPorLibro,
                        datos.cantidadLibros,
                        datos.carnesEstudiante,
                        datos.nombresEstudiante,
                        datos.apellidosEstudiante,
                        datos.cantidadEstudiantes,
                        datos.carnesPrestamo,
                        datos.codigosPrestamo,
                        datos.cantidadPrestamos
                    );
                    break;

                case '9':
                    cout << "Programa finalizado correctamente.\n";
                    break;

                default:
                    cout << "[Error]: elija una opción válida ingresando "
                         << "un número del 1 al 9.\n";
                    break;
            }

            if (confirmacion != nullptr) {
                if (! guardarDatos(datos)) {
                    cerr << "[Error]: no se pudo guardar el cambio en biblioteca.txt.\n";
                    return 1;
                }
                cout << confirmacion;
            }
        }
    } while (opcion != '9' && entradaDisponible());

    if (! entradaDisponible()) {
        cout << "\n\n[Fin de entrada]: el programa ha finalizado.\n";
    }

    return 0;
} catch (const ios_base::failure& error) {
    cerr << "[Error]: " << error.what() << '\n';
    return 1;
}
