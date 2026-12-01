#include <cerrno>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <ctime>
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
const int CANTIDAD_CATEGORIAS = 5;
const string CATEGORIAS[CANTIDAD_CATEGORIAS] = {
    "Literatura", "Ciencias", "Informática", "Sociales", "Otra"
};
const int ANIO_ACTUAL = obtenerAnioActual();
const char ARCHIVO_DATOS[] = "biblioteca.txt";
const char ENCABEZADO_DATOS[] = "BIBLIOTECA 1";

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
    return ! texto.empty() && texto.find_first_not_of("0123456789") == string::npos;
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
            istringstream valor(entrada);

            if (! esNumeroNatural(entrada)) {
                cout << "[Error]: " << nombreCampo
                     << " debe escribirse utilizando solamente números.\n";
            } else if (! (valor >> numero) ||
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
    while (entradaDisponible()) {
        cout << "Seleccione la categoría:\n";
        for (int i = 0; i < CANTIDAD_CATEGORIAS; i++) {
            cout << i + 1 << ". " << CATEGORIAS[i] << '\n';
        }

        string opcion = leerTexto("Ingrese un número del 1 al 5: ");
        if (opcion.length() == 1 && opcion[0] >= '1' && opcion[0] <= '5') {
            return CATEGORIAS[opcion[0] - '1'];
        }
        if (entradaDisponible()) {
            cout << "[Error]: elija una categoría válida ingresando un número del 1 al 5.\n";
        }
    }

    return "";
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
    while (entradaDisponible()) {
        string respuesta = leerTexto(mensaje);

        if (respuesta == "S" || respuesta == "s") {
            return true;
        }
        if (respuesta == "N" || respuesta == "n") {
            return false;
        }
        if (entradaDisponible()) {
            cout << "[Error]: responda S para sí o N para no.\n";
        }
    }

    return false;
}

// ============================================================
// Búsquedas
// ============================================================

// Devolver la posición de un valor dentro de un arreglo, o -1 si no existe.
int buscarPosicion(const string valores[], int cantidad, const string& valorBuscado) {
    for (int i = 0; i < cantidad; i++) {
        if (valores[i] == valorBuscado) {
            return i;
        }
    }

    return -1;
}

// Devolver la posición del préstamo activo de ese estudiante y libro, o -1.
int buscarPrestamo(
    const string carnesPrestamo[],
    const string codigosPrestamo[],
    int cantidadPrestamos,
    const string& carne,
    const string& codigo
) {
    for (int i = 0; i < cantidadPrestamos; i++) {
        if (carnesPrestamo[i] == carne && codigosPrestamo[i] == codigo) {
            return i;
        }
    }

    return -1;
}

struct CoincidenciaArchivo {
    int posicion = -1;
    string campos;
};

// Buscar una clave en la sección correspondiente del archivo de texto.
// La posición coincide con el orden de los registros cargados al iniciar.
CoincidenciaArchivo buscarEnArchivo(
    char tipoBuscado,
    int cantidad,
    const string& claveBuscada,
    const string& codigoBuscado = ""
) {
    CoincidenciaArchivo coincidencia;
    if (cantidad == 0) {
        return coincidencia;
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
                coincidencia.posicion = posicion;
                getline(registro, coincidencia.campos);
                return coincidencia;
            }
            posicion++;
        }
    }

    if (archivo.bad() || posicion != cantidad) {
        throw ios_base::failure("No se pudo completar la búsqueda en biblioteca.txt.");
    }
    return coincidencia;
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
            if (buscarEnArchivo(tipoRegistro, cantidad, valor).posicion != -1) {
                cout << "[Error]: " << mensajeRepetido << '\n';
            } else {
                valido = true;
            }
        }
    }

    return valor;
}

// Registrar un libro en los arreglos paralelos.
bool registrarLibro(DatosBiblioteca& datos) {
    if (datos.cantidadLibros >= MAX_REGISTROS) {
        cout << "[Error]: no hay espacio para registrar más libros.\n";
        return false;
    }

    int posicion = datos.cantidadLibros;

    cout << "\n=== REGISTRO DE NUEVO LIBRO ===\n";

    datos.codigosLibro[posicion] = leerValorUnico(
        'L',
        datos.cantidadLibros,
        "Ingrese el código del libro: ",
        "El código",
        "ya existe un libro con ese código."
    );
    datos.titulosLibro[posicion] = leerCampoNoVacio("Ingrese el título: ", "El título");
    datos.autoresLibro[posicion] = leerCampoNoVacio("Ingrese el autor: ", "El autor");

    datos.aniosPublicacion[posicion] = leerEnteroEnRango(
        "Ingrese el año de publicación: ",
        "El año de publicación",
        1,
        ANIO_ACTUAL
    );
    datos.categoriasLibro[posicion] = leerCategoria();
    datos.ejemplaresLibro[posicion] = leerEnteroEnRango(
        "Ingrese la cantidad de ejemplares: ",
        "La cantidad de ejemplares",
        1,
        MAX_EJEMPLARES
    );

    // Solo se confirma el registro si se completaron todos los datos.
    if (entradaDisponible()) {
        datos.prestamosPorLibro[posicion] = 0;
        datos.cantidadLibros++;
        return true;
    }

    return false;
}

// Registrar un estudiante en los arreglos paralelos.
bool registrarEstudiante(DatosBiblioteca& datos) {
    if (datos.cantidadEstudiantes >= MAX_REGISTROS) {
        cout << "[Error]: no hay espacio para registrar más estudiantes.\n";
        return false;
    }

    int posicion = datos.cantidadEstudiantes;

    cout << "\n=== REGISTRO DE NUEVO ESTUDIANTE ===\n";

    datos.carnesEstudiante[posicion] = leerValorUnico(
        'E',
        datos.cantidadEstudiantes,
        "Ingrese el carné del estudiante: ",
        "El carné",
        "ya existe un estudiante con ese carné."
    );
    datos.nombresEstudiante[posicion] = leerCampoNoVacio("Ingrese los nombres: ", "Los nombres");
    datos.apellidosEstudiante[posicion] = leerCampoNoVacio("Ingrese los apellidos: ", "Los apellidos");

    // Solo se confirma el registro si se completaron todos los datos.
    if (entradaDisponible()) {
        datos.cantidadEstudiantes++;
        return true;
    }

    return false;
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
void buscarLibro(int cantidadLibros) {
    if (cantidadLibros == 0) {
        cout << "No hay libros registrados.\n";
    } else {
        string codigoBuscado = leerCampoNoVacio(
            "Ingrese el código del libro que desea buscar: ",
            "El código"
        );

        if (entradaDisponible()) {
            CoincidenciaArchivo libro = buscarEnArchivo('L', cantidadLibros, codigoBuscado);

            if (libro.posicion != -1) {
                istringstream registro(libro.campos);
                string titulo, autor, categoria;
                int anio, ejemplares;
                if (! (registro >> quoted(titulo) >> quoted(autor) >> anio >> quoted(categoria) >> ejemplares)) {
                    throw ios_base::failure("Hay un libro incompleto en biblioteca.txt.");
                }
                mostrarLibro(codigoBuscado, titulo, autor, anio, categoria, ejemplares, libro.posicion);

                if (ejemplares == 0) {
                    cout << "No hay ejemplares disponibles para este libro.\n";
                }
            } else {
                cout << "[Error]: no existe un libro con ese código.\n";
            }
        }
    }
}

// Mostrar todos los libros o buscar un libro por código.
void consultarLibros(const DatosBiblioteca& datos) {
    if (datos.cantidadLibros == 0) {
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

                        for (int i = 0; i < datos.cantidadLibros; i++) {
                            mostrarLibro(
                                datos.codigosLibro[i],
                                datos.titulosLibro[i],
                                datos.autoresLibro[i],
                                datos.aniosPublicacion[i],
                                datos.categoriasLibro[i],
                                datos.ejemplaresLibro[i],
                                i
                            );
                        }
                        break;

                    case '2':
                        buscarLibro(datos.cantidadLibros);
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
void consultarEstudiantes(const DatosBiblioteca& datos) {
    if (datos.cantidadEstudiantes == 0) {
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

                        for (int i = 0; i < datos.cantidadEstudiantes; i++) {
                            mostrarEstudiante(
                                datos.carnesEstudiante[i],
                                datos.nombresEstudiante[i],
                                datos.apellidosEstudiante[i],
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
                            CoincidenciaArchivo estudiante =
                                buscarEnArchivo('E', datos.cantidadEstudiantes, carneBuscado);

                            if (estudiante.posicion != -1) {
                                istringstream registro(estudiante.campos);
                                string nombres, apellidos;
                                if (! (registro >> quoted(nombres) >> quoted(apellidos))) {
                                    throw ios_base::failure("Hay un estudiante incompleto en biblioteca.txt.");
                                }
                                mostrarEstudiante(carneBuscado, nombres, apellidos, estudiante.posicion);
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
void consultarPrestamos(const DatosBiblioteca& datos) {
    if (datos.cantidadPrestamos == 0) {
        cout << "No hay préstamos activos.\n";
    } else {
        cout << "\n===== PRÉSTAMOS ACTIVOS (" << datos.cantidadPrestamos << ") =====\n";

        for (int i = 0; i < datos.cantidadPrestamos; i++) {
            int indiceEstudiante = buscarPosicion(datos.carnesEstudiante, datos.cantidadEstudiantes, datos.carnesPrestamo[i]);
            int indiceLibro = buscarPosicion(datos.codigosLibro, datos.cantidadLibros, datos.codigosPrestamo[i]);

            cout << "Préstamo número " << i + 1 << '\n'
                 << "Estudiante: " << datos.carnesPrestamo[i] << " - "
                 << datos.nombresEstudiante[indiceEstudiante] << ' '
                 << datos.apellidosEstudiante[indiceEstudiante] << '\n'
                 << "Libro: " << datos.codigosPrestamo[i] << " - "
                 << datos.titulosLibro[indiceLibro] << '\n'
                 << "--------------------------------\n";
        }
    }
}

// ============================================================
// Préstamos y devoluciones
// ============================================================

// Pedir un carné, buscar al estudiante y mostrar su nombre.
// Devolver su posición, o -1 si no existe o si terminó la entrada.
int seleccionarEstudiante(const DatosBiblioteca& datos) {
    int posicion = -1;

    string carne = leerCampoNoVacio(
        "Ingrese el carné del estudiante: ",
        "El carné"
    );

    if (entradaDisponible()) {
        posicion = buscarEnArchivo('E', datos.cantidadEstudiantes, carne).posicion;

        if (posicion == -1) {
            cout << "[Error]: no existe un estudiante con ese carné.\n";
        } else {
            cout << "Estudiante: " << datos.nombresEstudiante[posicion] << ' '
                 << datos.apellidosEstudiante[posicion] << '\n';
        }
    }

    return posicion;
}

// Pedir un código, buscar el libro y mostrar su título y existencias.
// Devolver su posición, o -1 si no existe o si terminó la entrada.
int seleccionarLibro(const DatosBiblioteca& datos) {
    int posicion = -1;

    string codigo = leerCampoNoVacio(
        "Ingrese el código del libro: ",
        "El código"
    );

    if (entradaDisponible()) {
        posicion = buscarEnArchivo('L', datos.cantidadLibros, codigo).posicion;

        if (posicion == -1) {
            cout << "[Error]: no existe un libro con ese código.\n";
        } else {
            cout << "Libro: " << datos.titulosLibro[posicion] << " - "
                 << datos.autoresLibro[posicion]
                 << " (ejemplares disponibles: " << datos.ejemplaresLibro[posicion] << ")\n";
        }
    }

    return posicion;
}

// Agregar un préstamo activo al final de los arreglos de préstamos.
void agregarPrestamo(DatosBiblioteca& datos, const string& carne, const string& codigo) {
    datos.carnesPrestamo[datos.cantidadPrestamos] = carne;
    datos.codigosPrestamo[datos.cantidadPrestamos] = codigo;
    datos.cantidadPrestamos++;
}

// Eliminar un préstamo activo moviendo los registros posteriores una posición.
void eliminarPrestamo(DatosBiblioteca& datos, int posicion) {
    for (int i = posicion; i < datos.cantidadPrestamos - 1; i++) {
        datos.carnesPrestamo[i] = datos.carnesPrestamo[i + 1];
        datos.codigosPrestamo[i] = datos.codigosPrestamo[i + 1];
    }

    datos.cantidadPrestamos--;
}

// Prestar un libro a un estudiante si hay ejemplares disponibles.
// Buscar al estudiante y al libro, mostrar sus datos y pedir confirmación.
// Un estudiante no puede tener dos ejemplares del mismo libro a la vez.
bool registrarPrestamo(DatosBiblioteca& datos) {
    cout << "\n=== PRÉSTAMO DE LIBRO ===\n";

    if (datos.cantidadEstudiantes == 0) {
        cout << "[Error]: no hay estudiantes registrados para realizar préstamos.\n";
        return false;
    }
    if (datos.cantidadLibros == 0) {
        cout << "[Error]: no hay libros registrados para realizar préstamos.\n";
        return false;
    }

    int indiceEstudiante = seleccionarEstudiante(datos);
    if (indiceEstudiante == -1) {
        return false;
    }

    int indiceLibro = seleccionarLibro(datos);
    if (indiceLibro == -1) {
        return false;
    }

    int prestamoExistente = buscarEnArchivo(
        'P',
        datos.cantidadPrestamos,
        datos.carnesEstudiante[indiceEstudiante],
        datos.codigosLibro[indiceLibro]
    ).posicion;

    if (prestamoExistente != -1) {
        cout << "[Error]: el estudiante ya tiene prestado un ejemplar de este libro.\n";
    } else if (datos.ejemplaresLibro[indiceLibro] <= 0) {
        cout << "[Error]: no es posible realizar el préstamo porque no hay ejemplares disponibles.\n";
    } else if (datos.cantidadPrestamos >= MAX_REGISTROS) {
        cout << "[Error]: no hay espacio para registrar más préstamos activos.\n";
    } else if (datos.prestamosPorLibro[indiceLibro] == numeric_limits<unsigned long long>::max()) {
        cout << "[Error]: se alcanzó el máximo de préstamos acumulados para este libro.\n";
    } else if (leerConfirmacion("¿Confirmar el préstamo? (S/N): ")) {
        agregarPrestamo(
            datos,
            datos.carnesEstudiante[indiceEstudiante],
            datos.codigosLibro[indiceLibro]
        );
        datos.ejemplaresLibro[indiceLibro]--;
        datos.prestamosPorLibro[indiceLibro]++;
        return true;
    } else if (entradaDisponible()) {
        cout << "Préstamo cancelado.\n";
    }

    return false;
}

// Registrar la devolución de un libro prestado.
// Buscar al estudiante, al libro y el préstamo activo, y pedir confirmación.
bool devolverLibro(DatosBiblioteca& datos) {
    cout << "\n=== DEVOLUCIÓN DE LIBRO ===\n";

    if (datos.cantidadPrestamos == 0) {
        cout << "[Error]: no hay préstamos activos para devolver.\n";
        return false;
    }

    int indiceEstudiante = seleccionarEstudiante(datos);
    if (indiceEstudiante == -1) {
        return false;
    }

    int indiceLibro = seleccionarLibro(datos);
    if (indiceLibro == -1) {
        return false;
    }

    int indicePrestamo = buscarEnArchivo(
        'P',
        datos.cantidadPrestamos,
        datos.carnesEstudiante[indiceEstudiante],
        datos.codigosLibro[indiceLibro]
    ).posicion;

    if (indicePrestamo == -1) {
        cout << "[Error]: no existe un préstamo activo de ese libro para ese estudiante.\n";
    } else if (leerConfirmacion("¿Confirmar la devolución? (S/N): ")) {
        eliminarPrestamo(datos, indicePrestamo);
        datos.ejemplaresLibro[indiceLibro]++;
        return true;
    } else if (entradaDisponible()) {
        cout << "Devolución cancelada.\n";
    }

    return false;
}

// ============================================================
// Reportes
// ============================================================

// Mostrar los libros que tienen cero ejemplares disponibles.
void reporteLibrosSinExistencias(const DatosBiblioteca& datos) {
    cout << "\n===== LIBROS SIN EXISTENCIAS =====\n";

    if (datos.cantidadLibros == 0) {
        cout << "No hay libros registrados.\n";
    } else {
        bool hayLibrosSinExistencias = false;

        for (int i = 0; i < datos.cantidadLibros; i++) {
            if (datos.ejemplaresLibro[i] == 0) {
                mostrarLibro(
                    datos.codigosLibro[i],
                    datos.titulosLibro[i],
                    datos.autoresLibro[i],
                    datos.aniosPublicacion[i],
                    datos.categoriasLibro[i],
                    datos.ejemplaresLibro[i],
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
void reporteLibrosMasPrestados(const DatosBiblioteca& datos) {
    int indicesLibros[MAX_REGISTROS];
    int cantidadLibrosPrestados = 0;

    for (int i = 0; i < datos.cantidadLibros; i++) {
        if (datos.prestamosPorLibro[i] > 0) {
            indicesLibros[cantidadLibrosPrestados] = i;
            cantidadLibrosPrestados++;
        }
    }

    // Ordenar por inserción usando los índices de los libros.
    for (int i = 1; i < cantidadLibrosPrestados; i++) {
        int indiceLibro = indicesLibros[i];
        int posicion = i;

        while (posicion > 0 &&
               datos.prestamosPorLibro[indicesLibros[posicion - 1]] < datos.prestamosPorLibro[indiceLibro]) {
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

            cout << "Código: " << datos.codigosLibro[indiceLibro] << '\n'
                 << "Título: " << datos.titulosLibro[indiceLibro] << '\n'
                 << "Préstamos acumulados: " << datos.prestamosPorLibro[indiceLibro] << '\n'
                 << "--------------------------------\n";
        }
    }
}

// Contar los títulos registrados en cada categoría y mostrar el total.
void reporteLibrosPorCategoria(const DatosBiblioteca& datos) {
    int librosPorCategoria[CANTIDAD_CATEGORIAS] = {0};

    for (int i = 0; i < datos.cantidadLibros; i++) {
        int posicion = buscarPosicion(CATEGORIAS, CANTIDAD_CATEGORIAS, datos.categoriasLibro[i]);

        if (posicion != -1) {
            librosPorCategoria[posicion]++;
        }
    }

    cout << "\n===== LIBROS POR CATEGORÍA =====\n";

    for (int i = 0; i < CANTIDAD_CATEGORIAS; i++) {
        cout << CATEGORIAS[i] << ": " << librosPorCategoria[i] << '\n';
    }

    cout << "Total de títulos registrados: " << datos.cantidadLibros << '\n';
}

// Mostrar el total de estudiantes registrados.
void reporteEstudiantesRegistrados(int cantidadEstudiantes) {
    cout << "\n===== ESTUDIANTES REGISTRADOS =====\n"
         << "Total de estudiantes registrados: " << cantidadEstudiantes << '\n';
}

// Contar una vez a cada estudiante que tenga algún préstamo activo.
void reporteUsuariosConPrestamosActivos(const DatosBiblioteca& datos) {
    int cantidadUsuarios = 0;

    for (int i = 0; i < datos.cantidadEstudiantes; i++) {
        if (buscarPosicion(datos.carnesPrestamo, datos.cantidadPrestamos, datos.carnesEstudiante[i]) != -1) {
            cantidadUsuarios++;
        }
    }

    cout << "\n===== USUARIOS CON PRÉSTAMOS ACTIVOS =====\n"
         << "Total de estudiantes con préstamos activos: " << cantidadUsuarios << '\n';
}

// Mostrar el submenú y ejecutar el reporte seleccionado.
void mostrarReportes(const DatosBiblioteca& datos) {
    char opcionReporte;

    do {
        cout << "\n=== REPORTES ===\n"
             << "1. Ver libros con cero existencias\n"
             << "2. Ver libros más prestados\n"
             << "3. Cantidad de libros por categoría\n"
             << "4. Cantidad de estudiantes registrados\n"
             << "5. Cantidad de usuarios con préstamos activos\n"
             << "6. Consultar préstamos activos\n"
             << "7. Regresar al menú principal\n";

        opcionReporte = obtenerOpcion(leerTexto("Ingrese una opción: "));

        if (entradaDisponible()) {
            switch (opcionReporte) {
                case '1':
                    reporteLibrosSinExistencias(datos);
                    break;

                case '2':
                    reporteLibrosMasPrestados(datos);
                    break;

                case '3':
                    reporteLibrosPorCategoria(datos);
                    break;

                case '4':
                    reporteEstudiantesRegistrados(datos.cantidadEstudiantes);
                    break;

                case '5':
                    reporteUsuariosConPrestamosActivos(datos);
                    break;

                case '6':
                    consultarPrestamos(datos);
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
         << "1. Registrar libros\n"
         << "2. Registrar estudiantes\n"
         << "3. Consultar libros\n"
         << "4. Consultar estudiantes\n"
         << "5. Registrar préstamo\n"
         << "6. Registrar devolución\n"
         << "7. Buscar libro\n"
         << "8. Mostrar reportes\n"
         << "9. Salir\n"
         << "================================================================================\n";
}

// Cargar los datos y atender el menú hasta salir.
int ejecutarBiblioteca() {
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
            string confirmacion;

            switch (opcion) {
                case '1':
                    if (registrarLibro(datos)) {
                        confirmacion = "\n¡Libro registrado correctamente!\n";
                    }
                    break;

                case '2':
                    if (registrarEstudiante(datos)) {
                        confirmacion = "\n¡Estudiante registrado correctamente!\n";
                    }
                    break;

                case '3':
                    consultarLibros(datos);
                    break;

                case '4':
                    consultarEstudiantes(datos);
                    break;

                case '5':
                    if (registrarPrestamo(datos)) {
                        confirmacion = "¡Préstamo registrado correctamente!\n";
                    }
                    break;

                case '6':
                    if (devolverLibro(datos)) {
                        confirmacion = "¡Libro devuelto correctamente!\n";
                    }
                    break;

                case '7':
                    buscarLibro(datos.cantidadLibros);
                    break;

                case '8':
                    mostrarReportes(datos);
                    break;

                case '9':
                    cout << "Programa finalizado correctamente.\n";
                    break;

                default:
                    cout << "[Error]: elija una opción válida ingresando "
                         << "un número del 1 al 9.\n";
                    break;
            }

            if (! confirmacion.empty()) {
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
}

// Evitar que dos instancias modifiquen el archivo al mismo tiempo.
int main() {
    int archivoBloqueo = open("biblioteca.txt.lock", O_CREAT | O_RDWR, 0600);
    if (archivoBloqueo == -1 || flock(archivoBloqueo, LOCK_EX | LOCK_NB) != 0) {
        if (archivoBloqueo != -1) {
            close(archivoBloqueo);
        }
        cerr << "[Error]: no se pudo bloquear biblioteca.txt. "
             << "Compruebe los permisos y cierre otras instancias.\n";
        return 1;
    }

    int resultado = 1;
    try {
        resultado = ejecutarBiblioteca();
    } catch (const ios_base::failure& error) {
        cerr << "[Error]: " << error.what() << '\n';
    }
    close(archivoBloqueo);
    return resultado;
}
