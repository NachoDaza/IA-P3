#include "AgenteEstudiante.hpp"
#include "Tablero.hpp"
#include <iostream>
#include <limits>
#include <vector>
#include <algorithm>
#include <cmath>
#include <functional>

AgenteEstudiante::AgenteEstudiante(int id, int profundidadMax, double tiempoMax, int numHeuristica, ModoJuego modo) 
    : id(id), profundidadMax(profundidadMax), tiempoMaxSegundos(tiempoMax), numHeuristica(numHeuristica), modo(modo), abortarBanda(false) {
    nodosVisitados = 0;
}

bool AgenteEstudiante::tieneLimiteDeTiempo() const {
    return modo != ModoJuego::STATUS;
}

/********************************************************************************************************/
/*                                  METODOS YA IMPLEMENTADOS                                            */
/********************************************************************************************************/

std::pair<int, int> AgenteEstudiante::think(const Tablero& tablero) {
    std::pair<int, int> mejor;
    nodosVisitados = 0;
    abortarBanda = false;
    inicioBusqueda = std::chrono::steady_clock::now();

    switch (modo)
    {
    case ModoJuego::ALEATORIO:
        return JuegaAleatorio(tablero);
        break;
    
    case ModoJuego::STATUS:
        Status(tablero, mejor);
        return mejor;
        break;    

    case ModoJuego::MINIMAX:
        minimax(tablero, 0, profundidadMax, mejor);
        return mejor;
        break; 

    case ModoJuego::INTELIGENTE:
        return JuegaInteligente(tablero);   
        break;
    }
        
    return {-1, -1};
}

/**
 * @brief Compara dos tableros para identificar cuál ha sido el movimiento realizado.
 * @param padre Estado inicial del tablero.
 * @param hijo Estado resultante tras un movimiento.
 * @return Un par (fila, columna) con la posición de la nueva pieza.
 */
std::pair<int, int> SacarMovimiento(const Tablero& padre, const Tablero &hijo){
    for(int f=0; f<padre.getFilas(); ++f)
        for(int c=0; c<padre.getColumnas(); ++c)
            if (padre.getCelda(f,c) == 0 && hijo.getCelda(f,c) != 0) 
                return {f, c};
    return {-1, -1};
}

/**
 * @brief Implementa un agente que juega de forma totalmente aleatoria.
 * @param tablero Estado actual del juego.
 * @return La jugada elegida al azar.
 */
std::pair<int, int> AgenteEstudiante::JuegaAleatorio(const Tablero& tablero) {

    // Calculo los tableros descendientes de tablero
    auto sucesores = tablero.getSucesores();

    // Si no tiene descendientes, paso el turno
    if (sucesores.empty()) return {-1, -1};

    // Elijo aleatoriamente uno de los descendientes
    int elegido = rand() % sucesores.size();

    // Saco el movimiento realizado comparando el tablero original con el elegido.
    std::pair<int,int> Mov = SacarMovimiento(tablero, sucesores[elegido]);

    return Mov;
}

/********************************************************************************************************/
/*                                              STATUS                                                  */
/********************************************************************************************************/

/**
 * @brief Algoritmo de resolución completa para estados de final de juego.
 * Determina si una posición está matemáticamente ganada, perdida o empatada.
 * @param tablero Estado a evaluar.
 * @param Mov [Salida] La jugada óptima encontrada.
 * @return Resultado del análisis (VICTORIA, DERROTA o EMPATE).
 */
AgenteEstudiante::Resultado AgenteEstudiante::Status(const Tablero &tablero, std::pair<int,int> &Mov) {
    /* ============== Este trozo de código se tiene que quedar aquí  =============== */
    nodosVisitados++;
    /* ============== Empieza a partir de aquí tu implementación  =============== */

    int ganador = tablero.comprobarGanador();

    // Si ganador = 0 es que no hay ganador, y si ganador = -1 es que hay empate 
    if (ganador == id) return Resultado::VICTORIA;
    if (ganador != 0 && ganador != -1) return Resultado::DERROTA;

    // Si hay empate o tablero sin casillas libres se desempata por lineas de 4
    if (ganador == -1 || tablero.estaLleno()) {
        int desempate = tablero.getGanadorDesempate();
        if (desempate == id) return Resultado::VICTORIA;
        if (desempate == -1) return Resultado::EMPATE;
        return Resultado::DERROTA;
    }

    // Si no hay movimiento valido copia tablero y se pasa turno (llamando recursivamente)
    if (!tablero.tieneMovimientosValidos()) {
        Tablero copia = tablero;
        copia.pasarTurno();
        std::pair<int,int> movimientoSkip;
        return Status(copia, movimientoSkip);
    }

    // Obtener sucesores
    auto sucesores = tablero.getSucesoresConMovimientos();

    // Si es nodo MAX (tu turno) busca VICTORIA, sino guarda empate cono minimo
    bool miTurno = (tablero.getJugadorTurno() == id);           

    Resultado mejorResultado = miTurno ? Resultado::DERROTA : Resultado::VICTORIA;

    for (auto& [hijo, movimiento] : sucesores) {
        std::pair<int,int> movimientoHijo;
        Resultado resultadoActual = Status(hijo, movimientoHijo);

        // Si es nodo MAX (tu turno) busca VICTORIA, sino guarda empate cono minimo
        // Si es nodo MIN (oponente) busca DERROTA tuya
        if (miTurno) {
            if (resultadoActual == Resultado::VICTORIA) {
                Mov = movimiento;
                return Resultado::VICTORIA;
            }
            if (resultadoActual == Resultado::EMPATE && mejorResultado == Resultado::DERROTA) {
                mejorResultado = Resultado::EMPATE;
                Mov = movimiento;
            }
            if (resultadoActual == Resultado::DERROTA && Mov == std::make_pair(-1,-1)) {
                Mov = movimiento;
            }
        } else {
            if (resultadoActual == Resultado::DERROTA) {
                Mov = movimiento;
                return Resultado::DERROTA;
            }
            if (resultadoActual == Resultado::EMPATE && mejorResultado == Resultado::VICTORIA) {
                mejorResultado = Resultado::EMPATE;
                Mov = movimiento;
            }
            if (resultadoActual == Resultado::VICTORIA && Mov == std::make_pair(-1,-1)) {
                Mov = movimiento;
            }
        }
    }
    return mejorResultado;
}

/********************************************************************************************************/
/*                                           MINIMAX                                                    */
/********************************************************************************************************/

/**
 * @brief Implementación del algoritmo Minimax clásico.
 * @param tablero Estado actual.
 * @param profundidad Nivel actual en el árbol de búsqueda.
 * @param prof_Max Límite de profundidad de la búsqueda.
 * @param Mov [Salida] La mejor jugada encontrada en la raíz.
 * @return Valor heurístico del estado.
 */
double AgenteEstudiante::minimax(const Tablero &tablero, int profundidad, int prof_Max, std::pair<int,int> &Mov) {
    /* ============== Este trozo de código se tiene que quedar aquí  =============== */
    nodosVisitados++;
    if (abortarBanda) return 0;
    
    if (std::chrono::duration<double>(std::chrono::steady_clock::now() - inicioBusqueda).count() > tiempoMaxSegundos) {
        abortarBanda = true;
        return 0;
    }
    /* ============== Empieza a partir de aquí tu implementación  =============== */

    // Casos terminales
    int ganador = tablero.comprobarGanador();
    if (ganador == id) return GANAR;

    // Si ganador = 0 es que no hay ganador, y si ganador = -1 es que hay empate 
    if (ganador != 0 && ganador != -1) return PERDER;

    // Si hay empate o tablero sin casillas libres se desempata por lineas de 4
    if (ganador == -1 || tablero.estaLleno()) {
        int desempate = tablero.getGanadorDesempate();
        if (desempate == id) return GANAR;
        if (desempate == -1) return 0;
        return PERDER;
    }

    // Límite de profundidad: evaluamos con heurística
    if (profundidad >= prof_Max) {
        return heuristica(tablero);
    }

    // Si no hay movimiento valido copia tablero y se pasa turno (llamando recursivamente)
    if (!tablero.tieneMovimientosValidos()) {
        Tablero copia = tablero;
        copia.pasarTurno();
        std::pair<int,int> movimientoSkip;
        return minimax(copia, profundidad + 1, prof_Max, movimientoSkip);
    }

    // Obtener sucesores
    auto sucesores = tablero.getSucesoresConMovimientos();

    // Si es nodo MAX (tu turno) busca VICTORIA, sino guarda empate cono minimo
    bool miTurno = (tablero.getJugadorTurno() == id);

    double mejorValor = miTurno ? MenosInfinito : MasInfinito;

    for (auto& [hijo, movimiento] : sucesores) {
        std::pair<int,int> movimientoHijo;
        double valor = minimax(hijo, profundidad + 1, prof_Max, movimientoHijo);

        // Si es nodo MAX (tu turno) busca VICTORIA, sino guarda empate cono minimo
        // Si es nodo MIN (oponente) busca DERROTA tuya
        if (miTurno) {
            if (valor > mejorValor) {
                mejorValor = valor;
                Mov = movimiento;
            }
        } else {
            if (valor < mejorValor) {
                mejorValor = valor;
                Mov = movimiento;
            }
        }
    }

    return mejorValor;
}

/********************************************************************************************************/
/*                                           ALFA BETA                                                  */
/********************************************************************************************************/

/**
 * @brief Punto de entrada para el juego inteligente.
 * @param tablero Estado actual del juego.
 * @return La jugada elegida por el algoritmo de búsqueda.
 */
std::pair<int, int> AgenteEstudiante::JuegaInteligente(const Tablero& tablero) {
    std::pair<int,int> Mov;

    double valor = alfaBeta(tablero, 0, profundidadMax, MenosInfinito, MasInfinito, Mov);
    std::cout << "Valor Minimax: " << valor << "\tJugada: (" << Mov.first << ", " << Mov.second << ")\n";
    return Mov;
}

/**
 * @brief Implementación del algoritmo Minimax con Poda Alfa-Beta.
 * @param tablero Estado actual.
 * @param profundidad Nivel actual en el árbol de búsqueda.
 * @param prof_Max Límite de profundidad de la búsqueda.
 * @param alfa Valor mínimo garantizado para el jugador MAX.
 * @param beta Valor máximo garantizado para el jugador MIN.
 * @param Mov [Salida] La mejor jugada encontrada en la raíz.
 * @return Valor heurístico del estado tras la poda.
 */
double AgenteEstudiante::alfaBeta(const Tablero &tablero, int profundidad, int prof_Max, double alfa, double beta, std::pair<int,int> &Mov) {
    /* ============== Este trozo de código se tiene que quedar aquí  =============== */
    nodosVisitados++;
    if (abortarBanda) return 0;
    
    if (std::chrono::duration<double>(std::chrono::steady_clock::now() - inicioBusqueda).count() > tiempoMaxSegundos) {
        abortarBanda = true;
        return 0;
    }
    /* ============== Empieza a partir de aquí tu implementación  =============== */

    // Casos terminales
    int ganador = tablero.comprobarGanador();
    if (ganador == id) return GANAR;

    // Si ganador = 0 es que no hay ganador, y si ganador = -1 es que hay empate 
    if (ganador != 0 && ganador != -1) return PERDER;

    // Si hay empate o tablero sin casillas libres se desempata por lineas de 4
    if (ganador == -1 || tablero.estaLleno()) {
        int desempate = tablero.getGanadorDesempate();
        if (desempate == id) return GANAR;
        if (desempate == -1) return 0;
        return PERDER;
    }

    // Límite de profundidad
    if (profundidad >= prof_Max) {
        return heuristica(tablero);
    }

    // Si no hay movimiento valido copia tablero y se pasa turno (llamando recursivamente)
    if (!tablero.tieneMovimientosValidos()) {
        Tablero copia = tablero;
        copia.pasarTurno();
        std::pair<int,int> movimientoSkip;
        return alfaBeta(copia, profundidad + 1, prof_Max, alfa, beta, movimientoSkip);
    }

    // Obtener sucesores
    auto sucesores = tablero.getSucesoresConMovimientos();

    // Ordenar sucesores para mejorar la poda alfa-beta
    // Si es nodo MAX (tu turno) busca VICTORIA, sino guarda empate cono minimo
    bool miTurno = (tablero.getJugadorTurno() == id);
    std::sort(sucesores.begin(), sucesores.end(), [&](const auto& a, const auto& b) {
        double va = heuristica(a.first);
        double vb = heuristica(b.first);
        return miTurno ? (va > vb) : (va < vb);
    });
        
    double mejorValor = miTurno ? MenosInfinito : MasInfinito;

    for (auto& [hijo, movimiento] : sucesores) {
        std::pair<int,int> movimientoHijo;
        double valor = alfaBeta(hijo, profundidad + 1, prof_Max, alfa, beta, movimientoHijo);

        // alfa es mejor garantizado para MAX
        // beta es mejor garantizado para MIN
        // Nodo MAX alfa = max(alfa, mejorValor)
        // Nodo MIN beta = min(beta, mejorValor)
        if (miTurno) {
            if (valor > mejorValor) {
                mejorValor = valor;
                Mov = movimiento;
            }
            alfa = std::max(alfa, mejorValor);
        } else {
            if (valor < mejorValor) {
                mejorValor = valor;
                Mov = movimiento;
            }
            beta = std::min(beta, mejorValor);
        }

        // Poda porque el resto de sucesores no podrian mejorar el resultado desde el punto de vista del antecesor
        if (beta <= alfa) break;
    }

    return mejorValor;
}

/********************************************************************************************************/
/*                                           HEURISTICAS                                                */
/********************************************************************************************************/

/**
 * @brief Función heurística para evaluar la calidad de un tablero.
 * @param tablero Estado a evaluar.
 * @return Puntuación numérica (positiva para ventaja de J1, negativa para J2).
 */
double AgenteEstudiante::heuristica(const Tablero& tablero) {
    switch(numHeuristica) {
        case 0: return heuristicaPrueba(tablero);
                break;
        case 1: return heuristica1(tablero);
                break;
        case 2: return heuristica2(tablero);
                break;
        case 3: return heuristica3(tablero); 
                break;
        default: return heuristica1(tablero);
    }
}

/********************************************************************************************************/
/*                                  METODOS YA IMPLEMENTADOS                                            */
/********************************************************************************************************/

double AgenteEstudiante::heuristicaPrueba(const Tablero& tablero) {
    // n es el número de fichas en línea para ganar.
    int n = tablero.getNParaGanar();
    int oponente = (id == 1) ? 2 : 1;
    double score_positivo = 0;

    double score_negativo = 0;

    for (int f=0; f< tablero.getFilas(); f++ ){
        for (int c = 0; c< tablero.getColumnas(); c++){
            if (tablero.getCelda(f,c) != 0 ){
                int valor = tablero.getFilas()-abs(f-(tablero.getFilas()/2)) + tablero.getColumnas()-abs(c-(tablero.getColumnas()/2)); 
                if (tablero.getCelda(f,c) == id){
                  score_positivo += valor;
                 }
                else {
                  score_negativo += valor;
                }
            }
        }
    }

   
    return score_positivo - score_negativo;
}

/********************************************************************************************************/
/*                                         MIS HEURISTICAS                                              */
/********************************************************************************************************/

double AgenteEstudiante::heuristica1(const Tablero& tablero) {
    
    int oponente = (id == 1) ? 2 : 1;
    int n = tablero.getNParaGanar();
    double score = 0;

    // Casos terminales
    int ganador = tablero.comprobarGanador();
    if (ganador == id) return GANAR;
    if (ganador == oponente) return PERDER;

    int df[] = {0, 1, 1, 1};
    int dc[] = {1, 0, 1, -1};

    // Distintas ventanas de tamaño n en las que se puede ganar: 
    // Para cada dirección (horizontal, vertical, diagonal \ y diagonal /)
    for (int f = 0; f < tablero.getFilas(); f++) {
        for (int c = 0; c < tablero.getColumnas(); c++) {
            for (int d = 0; d < 4; d++) {
                int ff = f + df[d] * (n - 1);
                int cc = c + dc[d] * (n - 1);
                if (ff < 0 || ff >= tablero.getFilas()) continue;
                if (cc < 0 || cc >= tablero.getColumnas()) continue;

                int misPiezas = 0;
                int susPiezas = 0;
                double bonusCentro = 0;
                int huecosMios = 0;   // casillas vacías en ventana pura mía
                int huecosSuyos = 0;  // casillas vacías en ventana pura suya

                for (int k = 0; k < n; k++) {
                    int fk = f + df[d]*k;
                    int ck = c + dc[d]*k;
                    int celda = tablero.getCelda(fk, ck);
                    if (celda == id) misPiezas++;
                    else if (celda == oponente) susPiezas++;
                    bonusCentro += (tablero.getFilas() - abs(fk - tablero.getFilas()/2)) + (tablero.getColumnas() - abs(ck - tablero.getColumnas()/2));

                    // Penalizar casillas rojas dentro de ventanas propias
                    if (celda == 0) {
                        Tablero::TipoCelda tipo = tablero.getTipoCelda(fk, ck);
                        if (susPiezas == 0) huecosMios++;   // hueco en ventana potencialmente mía
                        if (misPiezas == 0) huecosSuyos++;
                    }
                }

                if (susPiezas == 0 && misPiezas > 0) {
                    double peso = pow(10.0, misPiezas);
                    // Amenaza si hay casi-linea con hueco libre
                    if (misPiezas == n - 1) peso *= 8.0;
                    // Amenaza potencial si hay n-2 con hueco libre (y no bloqueada por piezas del rival)
                    if (misPiezas == n - 2 && huecosMios >= 2) peso *= 3.0;
                    score += peso + bonusCentro * 0.1;
                }
                if (misPiezas == 0 && susPiezas > 0) {
                    double peso = pow(10.0, susPiezas);
                    // Bloqueo si el rival tiene casi-linea con hueco libre
                    if (susPiezas == n - 1) peso *= 15.0;
                    // Bloqueo si el rival tiene n-2 con hueco libre (y no bloqueada por piezas propias)
                    if (susPiezas == n - 2 && huecosSuyos >= 2) peso *= 4.0;
                    score -= peso + bonusCentro * 0.1;
                }
            }
        }
    }

    // Casillas especiales
    for (int f = 0; f < tablero.getFilas(); f++) {
        for (int c = 0; c < tablero.getColumnas(); c++) {
            int celda = tablero.getCelda(f, c);
            if (celda == 0) continue;

            Tablero::TipoCelda tipo = tablero.getTipoCelda(f, c);
            double centralidad = (tablero.getFilas() - abs(f - tablero.getFilas()/2))
                               + (tablero.getColumnas() - abs(c - tablero.getColumnas()/2));

            if (celda == id) {
                // Pieza propia en casilla verde: vale extra (turno extra obtenido)
                if (tipo == Tablero::TipoCelda::VERDE) score += 500.0 + centralidad;
                // Pieza propia en casilla roja: penaliza mucho (fue convertida al rival)
                if (tipo == Tablero::TipoCelda::ROJO)  score -= 800.0;
            } else {
                // Rival en verde: le dio turno extra, malo para nosotros
                if (tipo == Tablero::TipoCelda::VERDE) score -= 500.0;
                // Rival en roja: su pieza fue convertida a nuestra, bueno
                if (tipo == Tablero::TipoCelda::ROJO)  score += 800.0;
            }
        }
    }

    // Bonus por número de piezas en línea (ponderado exponencialmente para valorar más las líneas largas)
    for (int k = 2; k < n; k++) {
        double peso = pow(10.0, k);
        score += tablero.contarCombinaciones(k, id) * peso;
        score -= tablero.contarCombinaciones(k, oponente) * peso * 1.5;
    }
    return score;
}

double AgenteEstudiante::heuristica2(const Tablero& tablero) {
    int oponente = (id == 1) ? 2 : 1;
    int n = tablero.getNParaGanar();
    double score = 0;

    int ganador = tablero.comprobarGanador();
    if (ganador == id) return GANAR;
    if (ganador == oponente) return PERDER;

    int df[] = {0, 1, 1, 1};
    int dc[] = {1, 0, 1, -1};

    for (int f = 0; f < tablero.getFilas(); f++) {
        for (int c = 0; c < tablero.getColumnas(); c++) {
            for (int d = 0; d < 4; d++) {
                int ff = f + df[d] * (n - 1);
                int cc = c + dc[d] * (n - 1);
                if (ff < 0 || ff >= tablero.getFilas()) continue;
                if (cc < 0 || cc >= tablero.getColumnas()) continue;

                int misPiezas = 0;
                int susPiezas = 0;

                for (int k = 0; k < n; k++) {
                    int celda = tablero.getCelda(f + df[d]*k, c + dc[d]*k);
                    if (celda == id) misPiezas++;
                    else if (celda == oponente) susPiezas++;
                }

                if (susPiezas == 0 && misPiezas > 0) {
                    score += pow(10.0, misPiezas);
                }
                if (misPiezas == 0 && susPiezas > 0) {
                    score -= pow(10.0, susPiezas) * 1.5;
                }
            }
        }
    }
    return score;
}

double AgenteEstudiante::heuristica3(const Tablero& tablero) {
    int oponente = (id == 1) ? 2 : 1;
    int n = tablero.getNParaGanar();
    double score = 0;

    int ganador = tablero.comprobarGanador();
    if (ganador == id) return GANAR;
    if (ganador == oponente) return PERDER;

    int df[] = {0, 1, 1, 1};
    int dc[] = {1, 0, 1, -1};

    for (int f = 0; f < tablero.getFilas(); f++) {
        for (int c = 0; c < tablero.getColumnas(); c++) {
            for (int d = 0; d < 4; d++) {
                int ff = f + df[d] * (n - 1);
                int cc = c + dc[d] * (n - 1);
                if (ff < 0 || ff >= tablero.getFilas()) continue;
                if (cc < 0 || cc >= tablero.getColumnas()) continue;

                int misPiezas = 0;
                int susPiezas = 0;
                double bonusCentro = 0;

                for (int k = 0; k < n; k++) {
                    int fk = f + df[d]*k;
                    int ck = c + dc[d]*k;
                    int celda = tablero.getCelda(fk, ck);
                    if (celda == id) misPiezas++;
                    else if (celda == oponente) susPiezas++;
                    bonusCentro += (tablero.getFilas() - abs(fk - tablero.getFilas()/2))
                                 + (tablero.getColumnas() - abs(ck - tablero.getColumnas()/2));
                }

                if (susPiezas == 0 && misPiezas > 0) {
                    double peso = pow(10.0, misPiezas);
                    if (misPiezas == n - 1) peso *= 5.0;
                    score += peso + bonusCentro * 0.1;
                }
                if (misPiezas == 0 && susPiezas > 0) {
                    double peso = pow(10.0, susPiezas);
                    if (susPiezas == n - 1) peso *= 10.0;
                    score -= peso + bonusCentro * 0.1;
                }
            }
        }
    }
    return score;
}

