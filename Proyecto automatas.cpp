#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <stdexcept>
#include <cctype>

struct Reporte {
    int funciones_validas = 0;
    int funciones_invalidas = 0;
    int parametros_validos = 0;
    int parametros_invalidos = 0;
    int asignaciones_validas = 0;
    int asignaciones_invalidas = 0;
    int if_validos = 0;
    int if_invalidos = 0;
    int dowhile_validos = 0;
    int dowhile_invalidos = 0;
    int condiciones_validas = 0;
    int condiciones_invalidas = 0;

    std::vector<std::string> errores_lexicos;
    std::vector<std::string> errores_sintacticos;

    void agregarErrorLexico(int linea, const std::string& msg) {
        errores_lexicos.push_back("Error Lexico (Linea " + std::to_string(linea) + "): " + msg);
    }

    void agregarErrorSintactico(int linea, const std::string& msg) {
        errores_sintacticos.push_back("Error Sintactico (Linea " + std::to_string(linea) + "): " + msg);
    }

    void imprimir() const {
        std::cout << "\n--- REPORTE DE VALIDACION ---\n";
        std::cout << "Funciones: " << funciones_validas << " validas, " << funciones_invalidas << " invalidas\n";
        std::cout << "Parametros validos: " << parametros_validos << "\n";
        std::cout << "Parametros invalidos: " << parametros_invalidos << "\n";
        std::cout << "Asignaciones validas: " << asignaciones_validas << "\n";
        std::cout << "Asignaciones invalidas: " << asignaciones_invalidas << "\n";
        std::cout << "If validos: " << if_validos << "\n";
        std::cout << "If invalidos: " << if_invalidos << "\n";
        std::cout << "Do validos: " << dowhile_validos << "\n";
        std::cout << "Do invalidos: " << dowhile_invalidos << "\n";
        std::cout << "Condiciones validas: " << condiciones_validas << "\n";
        std::cout << "Condiciones invalidas: " << condiciones_invalidas << "\n";
        std::cout << "--------------------------------\n";
        
        if (!errores_lexicos.empty() || !errores_sintacticos.empty()) {
            std::cout << "Detalle de Errores:\n";
            for (const auto& err : errores_lexicos) {
                std::cout << err << "\n";
            }
            for (const auto& err : errores_sintacticos) {
                std::cout << err << "\n";
            }
        } else {
            std::cout << "Validacion completada sin errores.\n";
        }
    }
};

enum class TipoToken {
    ET_ABRIR,
    ET_CERRAR,
    ET_DIAGONAL,
    ET_FUNCION,
    ET_PARAMETROS,
    ET_CODIGO,
    ET_IF,
    ET_DOWHILE,
    ET_CONDICION,
    ID,
    NUMERO,
    OP_ASIGNAR,
    OP_RELACIONAL,
    OP_LOGICO,
    PUNTO_Y_COMA,
    COMA,
    FIN_DE_ARCHIVO,
    ERROR
};

const std::map<std::string, TipoToken> palabrasClave = {
    {"funcion",     TipoToken::ET_FUNCION},
    {"parametros",  TipoToken::ET_PARAMETROS},
    {"codigo",      TipoToken::ET_CODIGO},
    {"if",          TipoToken::ET_IF},
    {"dowhile",     TipoToken::ET_DOWHILE},
    {"condicion",   TipoToken::ET_CONDICION}
};

struct Token {
    TipoToken tipo;
    std::string lexema;
    int linea;

    Token(TipoToken t = TipoToken::ERROR, std::string l = "", int li = 0) 
        : tipo(t), lexema(l), linea(li) {}

    std::string aString() const {
        return "Linea " + std::to_string(linea) + ": " + lexema;
    }
};

class AnalizadorLexico {
public:
    AnalizadorLexico(const std::string& fuente, Reporte& reporte);
    Token siguienteToken();
    Token ver() const;
    Token verSiguiente() const;

private:
    const std::string& fuente;
    Reporte& reporte;
    int inicio = 0;
    int actual = 0;
    int linea = 1;

    bool esFin() const;
    char avanzar();
    
    char previsualizar() const;
    char previsualizarSiguiente() const;
    
    bool coincidir(char esperado);

    Token crearToken(TipoToken tipo);
    Token crearToken(TipoToken tipo, const std::string& lexema);
    Token errorToken(const std::string& mensaje);

    void saltarEspacios();
    Token tokenNumero();
    Token tokenIdentificador();
    
    Token escanearTokenUnico(int lookahead) const;
};

class AnalizadorSintactico {
public:
    AnalizadorSintactico(AnalizadorLexico& lexer, Reporte& reporte);
    void analizar();

private:
    struct ErrorParse : std::runtime_error {
        ErrorParse(const std::string& msg) : std::runtime_error(msg) {}
    };

    AnalizadorLexico& lexer;
    Reporte& reporte;
    
    Token tokenAnterior;
    Token tokenActual;

    void analizarPrograma();
    void analizarDefinicionFuncion();
    void analizarBloqueParametros();
    void analizarListaParams();
    void analizarBloqueCodigo();
    void analizarSentencia();
    void analizarAsignacion();
    void analizarEstructuraIf();
    void analizarEstructuraDoWhile();
    void analizarBloqueCondicion();
    void analizarCondicion();
    void analizarTerminoLogico();

    void avanzar();
    Token verActual() const;
    Token verAnterior() const;
    bool esFin() const;
    bool verificar(TipoToken tipo) const;
    bool coincidir(const std::vector<TipoToken>& tipos);
    Token consumir(TipoToken tipo, const std::string& mensaje);
    
    ErrorParse error(const Token& token, const std::string& mensaje);
    void sincronizar(TipoToken recoveryTag);
};

AnalizadorLexico::AnalizadorLexico(const std::string& fuente, Reporte& reporte)
    : fuente(fuente), reporte(reporte) {}

bool AnalizadorLexico::esFin() const {
    return actual >= fuente.length();
}

char AnalizadorLexico::avanzar() {
    return fuente[actual++];
}

char AnalizadorLexico::previsualizar() const {
    if (esFin()) return '\0';
    return fuente[actual];
}

Token AnalizadorLexico::ver() const {
    return escanearTokenUnico(1); 
}

Token AnalizadorLexico::verSiguiente() const {
    return escanearTokenUnico(2); 
}

char AnalizadorLexico::previsualizarSiguiente() const {
    if (actual + 1 >= fuente.length()) return '\0';
    return fuente[actual + 1];
}

bool AnalizadorLexico::coincidir(char esperado) {
    if (esFin()) return false;
    if (fuente[actual] != esperado) return false;
    actual++;
    return true;
}

Token AnalizadorLexico::crearToken(TipoToken tipo) {
    std::string lexema = fuente.substr(inicio, actual - inicio);
    return Token(tipo, lexema, linea);
}

Token AnalizadorLexico::crearToken(TipoToken tipo, const std::string& lexema) {
    return Token(tipo, lexema, linea);
}

Token AnalizadorLexico::errorToken(const std::string& mensaje) {
    reporte.agregarErrorLexico(linea, mensaje);
    return Token(TipoToken::ERROR, mensaje, linea);
}

void AnalizadorLexico::saltarEspacios() {
    while (true) {
        char c = previsualizar();
        switch (c) {
            case ' ':
            case '\r':
            case '\t':
                avanzar();
                break;
            case '\n':
                linea++;
                avanzar();
                break;
            default:
                return;
        }
    }
}

Token AnalizadorLexico::tokenNumero() {
    while (isdigit(previsualizar())) avanzar();
    return crearToken(TipoToken::NUMERO);
}

Token AnalizadorLexico::tokenIdentificador() {
    while (isalnum(previsualizar()) || previsualizar() == '_') avanzar();
    
    std::string texto = fuente.substr(inicio, actual - inicio);
    auto it = palabrasClave.find(texto);
    
    if (it == palabrasClave.end()) {
        return crearToken(TipoToken::ID);
    } else {
        return crearToken(it->second);
    }
}

Token AnalizadorLexico::escanearTokenUnico(int lookahead) const {
    int tempActual = actual;
    int tempLinea = linea;
    int tempInicio = inicio;

    if (lookahead > 0) {
        int tokensVistos = 0;
        
        while(tokensVistos < lookahead && tempActual < fuente.length()) {
             while (true) {
                if (tempActual >= fuente.length()) return Token(TipoToken::FIN_DE_ARCHIVO, "EOF", tempLinea);
                char c = fuente[tempActual];
                switch (c) {
                    case ' ':
                    case '\r':
                    case '\t':
                        tempActual++;
                        break;
                    case '\n':
                        tempLinea++;
                        tempActual++;
                        break;
                    default:
                        goto fin_espacios_lookahead; 
                }
            }
            fin_espacios_lookahead:;
            
            if (tempActual >= fuente.length()) return Token(TipoToken::FIN_DE_ARCHIVO, "EOF", tempLinea);
            
            tokensVistos++;
            if (tokensVistos == lookahead) break; 

            
            tempInicio = tempActual;
            char c = fuente[tempActual++];
            if (isalpha(c) || c == '_') {
                while (tempActual < fuente.length() && (isalnum(fuente[tempActual]) || fuente[tempActual] == '_')) tempActual++;
            } else if (isdigit(c)) {
                while (tempActual < fuente.length() && isdigit(fuente[tempActual])) tempActual++;
            } else {
                 switch (c) {
                    case '<': if (tempActual < fuente.length() && fuente[tempActual] == '=') tempActual++; break;
                    case '>': if (tempActual < fuente.length() && fuente[tempActual] == '=') tempActual++; break;
                    case '=': if (tempActual < fuente.length() && fuente[tempActual] == '=') tempActual++; break;
                    case '!': if (tempActual < fuente.length() && fuente[tempActual] == '=') tempActual++; break;
                    case '&': if (tempActual < fuente.length() && fuente[tempActual] == '&') tempActual++; break;
                    case '|': if (tempActual < fuente.length() && fuente[tempActual] == '|') tempActual++; break;
                }
            }
        }
    }

    
    while (true) {
        if (tempActual >= fuente.length()) return Token(TipoToken::FIN_DE_ARCHIVO, "EOF", tempLinea);
        char c = fuente[tempActual];
        switch (c) {
            case ' ':
            case '\r':
            case '\t':
                tempActual++;
                break;
            case '\n':
                tempLinea++;
                tempActual++;
                break;
            default:
                goto fin_espacios; 
        }
    }
    fin_espacios:;

    tempInicio = tempActual;
    if (tempActual >= fuente.length()) return Token(TipoToken::FIN_DE_ARCHIVO, "EOF", tempLinea);

    char c = fuente[tempActual++];
    
    if (isalpha(c) || c == '_') {
        while (tempActual < fuente.length() && (isalnum(fuente[tempActual]) || fuente[tempActual] == '_')) tempActual++;
        std::string texto = fuente.substr(tempInicio, tempActual - tempInicio);
        auto it = palabrasClave.find(texto);
        if (it == palabrasClave.end()) return Token(TipoToken::ID, texto, tempLinea);
        return Token(it->second, texto, tempLinea);
    }
    if (isdigit(c)) {
        while (tempActual < fuente.length() && isdigit(fuente[tempActual])) tempActual++;
        return Token(TipoToken::NUMERO, fuente.substr(tempInicio, tempActual - tempInicio), tempLinea);
    }

    switch (c) {
        case '<': return Token(tempActual < fuente.length() && fuente[tempActual] == '=' ? TipoToken::OP_RELACIONAL : TipoToken::ET_ABRIR, fuente.substr(tempInicio, (tempActual < fuente.length() && fuente[tempActual] == '=' ? 2 : 1)), tempLinea);
        case '>': return Token(tempActual < fuente.length() && fuente[tempActual] == '=' ? TipoToken::OP_RELACIONAL : TipoToken::ET_CERRAR, fuente.substr(tempInicio, (tempActual < fuente.length() && fuente[tempActual] == '=' ? 2 : 1)), tempLinea);
        case '/': return Token(TipoToken::ET_DIAGONAL, "/", tempLinea);
        case '=': return Token(tempActual < fuente.length() && fuente[tempActual] == '=' ? TipoToken::OP_RELACIONAL : TipoToken::OP_ASIGNAR, fuente.substr(tempInicio, (tempActual < fuente.length() && fuente[tempActual] == '=' ? 2 : 1)), tempLinea);
        case '!': return Token(tempActual < fuente.length() && fuente[tempActual] == '=' ? TipoToken::OP_RELACIONAL : TipoToken::ERROR, fuente.substr(tempInicio, (tempActual < fuente.length() && fuente[tempActual] == '=' ? 2 : 1)), tempLinea);
        case '&': return Token(tempActual < fuente.length() && fuente[tempActual] == '&' ? TipoToken::OP_LOGICO : TipoToken::ERROR, fuente.substr(tempInicio, (tempActual < fuente.length() && fuente[tempActual] == '&' ? 2 : 1)), tempLinea);
        case '|': return Token(tempActual < fuente.length() && fuente[tempActual] == '|' ? TipoToken::OP_LOGICO : TipoToken::ERROR, fuente.substr(tempInicio, (tempActual < fuente.length() && fuente[tempActual] == '|' ? 2 : 1)), tempLinea);
        case ';': return Token(TipoToken::PUNTO_Y_COMA, ";", tempLinea);
        case ',': return Token(TipoToken::COMA, ",", tempLinea);
    }

    return Token(TipoToken::ERROR, std::string(1, c), tempLinea);
}


Token AnalizadorLexico::siguienteToken() {
    saltarEspacios();
    inicio = actual;

    if (esFin()) return crearToken(TipoToken::FIN_DE_ARCHIVO, "EOF");

    char c = avanzar();

    if (isalpha(c) || c == '_') return tokenIdentificador();
    if (isdigit(c)) return tokenNumero();

    switch (c) {
        case '<':
            return crearToken(coincidir('=') ? TipoToken::OP_RELACIONAL : TipoToken::ET_ABRIR);
        case '>':
            return crearToken(coincidir('=') ? TipoToken::OP_RELACIONAL : TipoToken::ET_CERRAR);
        case '/': return crearToken(TipoToken::ET_DIAGONAL);
        case '=':
            return crearToken(coincidir('=') ? TipoToken::OP_RELACIONAL : TipoToken::OP_ASIGNAR);
        case '!':
            return crearToken(coincidir('=') ? TipoToken::OP_RELACIONAL : TipoToken::ERROR);
        case '&':
            return crearToken(coincidir('&') ? TipoToken::OP_LOGICO : TipoToken::ERROR);
        case '|':
            return crearToken(coincidir('|') ? TipoToken::OP_LOGICO : TipoToken::ERROR);
        case ';': return crearToken(TipoToken::PUNTO_Y_COMA);
        case ',': return crearToken(TipoToken::COMA);
    }

    return errorToken("Caracter inesperado: " + std::string(1, c));
}

AnalizadorSintactico::AnalizadorSintactico(AnalizadorLexico& lexer, Reporte& reporte)
    : lexer(lexer), reporte(reporte) {
    avanzar();
}

void AnalizadorSintactico::analizar() {
    try {
        analizarPrograma();
    } catch (const ErrorParse& e) {
        std::cerr << "Error irrecuperable: " << e.what() << std::endl;
    }
}

void AnalizadorSintactico::analizarPrograma() {
    while (!esFin()) {
        if (verificar(TipoToken::ET_ABRIR) && lexer.ver().tipo == TipoToken::ET_FUNCION) {
             analizarDefinicionFuncion();
        } else {
            reporte.agregarErrorSintactico(verActual().linea, "Se esperaba <funcion>.");
            avanzar(); 
            if (esFin()) break;
        }
    }
}

void AnalizadorSintactico::analizarDefinicionFuncion() {
    try {
        consumir(TipoToken::ET_ABRIR, "Se esperaba '<' para funcion.");
        consumir(TipoToken::ET_FUNCION, "Se esperaba 'funcion'.");
        consumir(TipoToken::ET_CERRAR, "Se esperaba '>' para funcion.");

        analizarBloqueParametros();
        analizarBloqueCodigo();

        consumir(TipoToken::ET_ABRIR, "Se esperaba '<' para /funcion.");
        consumir(TipoToken::ET_DIAGONAL, "Se esperaba '/' para /funcion.");
        consumir(TipoToken::ET_FUNCION, "Se esperaba 'funcion' de cierre.");
        consumir(TipoToken::ET_CERRAR, "Se esperaba '>' para /funcion.");

        reporte.funciones_validas++;
    } catch (const ErrorParse& e) {
        reporte.funciones_invalidas++;
        reporte.agregarErrorSintactico(verActual().linea, e.what());
        sincronizar(TipoToken::ET_FUNCION);
    }
}

void AnalizadorSintactico::analizarBloqueParametros() {
    consumir(TipoToken::ET_ABRIR, "Se esperaba '<' para parametros.");
    consumir(TipoToken::ET_PARAMETROS, "Se esperaba 'parametros'.");
    consumir(TipoToken::ET_CERRAR, "Se esperaba '>' para parametros.");

    analizarListaParams();

    consumir(TipoToken::ET_ABRIR, "Se esperaba '<' para /parametros.");
    consumir(TipoToken::ET_DIAGONAL, "Se esperaba '/' para /parametros.");
    consumir(TipoToken::ET_PARAMETROS, "Se esperaba 'parametros' de cierre.");
    consumir(TipoToken::ET_CERRAR, "Se esperaba '>' para /parametros.");
}

void AnalizadorSintactico::analizarListaParams() {
    if (verificar(TipoToken::ET_ABRIR)) return; 

    do {
        try {
            if (coincidir({TipoToken::ID, TipoToken::NUMERO})) {
                reporte.parametros_validos++;
            } else {
                throw error(verActual(), "Se esperaba ID o NUMERO en parametros.");
            }
        } catch (const ErrorParse& e) {
            reporte.parametros_invalidos++;
            reporte.agregarErrorSintactico(verActual().linea, e.what());
            while (!esFin() && !verificar(TipoToken::COMA) && !verificar(TipoToken::ET_ABRIR)) avanzar();
        }
    } while (coincidir({TipoToken::COMA}));
}


void AnalizadorSintactico::analizarBloqueCodigo() {
    consumir(TipoToken::ET_ABRIR, "Se esperaba '<' para codigo.");
    consumir(TipoToken::ET_CODIGO, "Se esperaba 'codigo'.");
    consumir(TipoToken::ET_CERRAR, "Se esperaba '>' para codigo.");

    while (!esFin() && !(verificar(TipoToken::ET_ABRIR) && lexer.ver().tipo == TipoToken::ET_DIAGONAL)) {
        analizarSentencia();
    }

    consumir(TipoToken::ET_ABRIR, "Se esperaba '<' para /codigo.");
    consumir(TipoToken::ET_DIAGONAL, "Se esperaba '/' para /codigo.");
    consumir(TipoToken::ET_CODIGO, "Se esperaba 'codigo' de cierre.");
    consumir(TipoToken::ET_CERRAR, "Se esperaba '>' para /codigo.");
}

void AnalizadorSintactico::analizarSentencia() {
    try {
        if (verificar(TipoToken::ID)) {
            analizarAsignacion();
        } else if (verificar(TipoToken::ET_ABRIR) && lexer.ver().tipo == TipoToken::ET_IF) {
            analizarEstructuraIf();
        } else if (verificar(TipoToken::ET_ABRIR) && lexer.ver().tipo == TipoToken::ET_DOWHILE) {
            analizarEstructuraDoWhile();
        } else {
            throw error(verActual(), "Se esperaba asignacion (ID), <if> o <dowhile>.");
        }
    } catch (const ErrorParse& e) {
        
        reporte.agregarErrorSintactico(verActual().linea, e.what());
        
        while (!esFin() && !verificar(TipoToken::PUNTO_Y_COMA) && !verificar(TipoToken::ET_ABRIR)) {
            avanzar();
        }
        if (verificar(TipoToken::PUNTO_Y_COMA)) avanzar(); 
    }
}

void AnalizadorSintactico::analizarAsignacion() {
    try {
        consumir(TipoToken::ID, "Se esperaba ID para asignacion.");
        consumir(TipoToken::OP_ASIGNAR, "Se esperaba '=' para asignacion.");
        if (!coincidir({TipoToken::ID, TipoToken::NUMERO})) {
            throw error(verActual(), "Se esperaba ID o NUMERO despues de '='.");
        }
        consumir(TipoToken::PUNTO_Y_COMA, "Se esperaba ';' al final de la asignacion.");
        reporte.asignaciones_validas++;
    } catch (const ErrorParse& e) {
        reporte.asignaciones_invalidas++;
        reporte.agregarErrorSintactico(verActual().linea, e.what());
        while (!esFin() && !verificar(TipoToken::PUNTO_Y_COMA) && !verificar(TipoToken::ET_ABRIR)) avanzar();
        if (verificar(TipoToken::PUNTO_Y_COMA)) avanzar();
    }
}

void AnalizadorSintactico::analizarEstructuraIf() {
    try {
        consumir(TipoToken::ET_ABRIR, "Se esperaba '<' para if.");
        consumir(TipoToken::ET_IF, "Se esperaba 'if'.");
        consumir(TipoToken::ET_CERRAR, "Se esperaba '>' para if.");

        analizarBloqueCondicion();
        analizarBloqueCodigo();

        consumir(TipoToken::ET_ABRIR, "Se esperaba '<' para /if.");
        consumir(TipoToken::ET_DIAGONAL, "Se esperaba '/' para /if.");
        consumir(TipoToken::ET_IF, "Se esperaba 'if' de cierre.");
        consumir(TipoToken::ET_CERRAR, "Se esperaba '>' para /if.");
        reporte.if_validos++;
    } catch (const ErrorParse& e) {
        reporte.if_invalidos++;
        reporte.agregarErrorSintactico(verActual().linea, e.what());
        sincronizar(TipoToken::ET_IF);
    }
}

void AnalizadorSintactico::analizarEstructuraDoWhile() {
    try {
        consumir(TipoToken::ET_ABRIR, "Se esperaba '<' para dowhile.");
        consumir(TipoToken::ET_DOWHILE, "Se esperaba 'dowhile'.");
        consumir(TipoToken::ET_CERRAR, "Se esperaba '>' para dowhile.");

        analizarBloqueCodigo();
        analizarBloqueCondicion();

        consumir(TipoToken::ET_ABRIR, "Se esperaba '<' para /dowhile.");
        consumir(TipoToken::ET_DIAGONAL, "Se esperaba '/' para /dowhile.");
        consumir(TipoToken::ET_DOWHILE, "Se esperaba 'dowhile' de cierre.");
        consumir(TipoToken::ET_CERRAR, "Se esperaba '>' para /dowhile.");
        reporte.dowhile_validos++;
    } catch (const ErrorParse& e) {
        reporte.dowhile_invalidos++;
        reporte.agregarErrorSintactico(verActual().linea, e.what());
        sincronizar(TipoToken::ET_DOWHILE);
    }
}


void AnalizadorSintactico::analizarBloqueCondicion() {
    try {
        consumir(TipoToken::ET_ABRIR, "Se esperaba '<' para condicion.");
        consumir(TipoToken::ET_CONDICION, "Se esperaba 'condicion'.");
        consumir(TipoToken::ET_CERRAR, "Se esperaba '>' para condicion.");

        analizarCondicion();

        consumir(TipoToken::ET_ABRIR, "Se esperaba '<' para /condicion.");
        consumir(TipoToken::ET_DIAGONAL, "Se esperaba '/' para /condicion.");
        consumir(TipoToken::ET_CONDICION, "Se esperaba 'condicion' de cierre.");
        consumir(TipoToken::ET_CERRAR, "Se esperaba '>' para /condicion.");
        reporte.condiciones_validas++;
    } catch (const ErrorParse& e) {
        reporte.condiciones_invalidas++;
        throw e;
    }
}

void AnalizadorSintactico::analizarCondicion() {
    analizarTerminoLogico();
    while (coincidir({TipoToken::OP_LOGICO})) {
        analizarTerminoLogico();
    }
}

void AnalizadorSintactico::analizarTerminoLogico() {
    if (!coincidir({TipoToken::ID, TipoToken::NUMERO})) {
        throw error(verActual(), "Se esperaba ID o NUMERO en condicion.");
    }
    consumir(TipoToken::OP_RELACIONAL, "Se esperaba operador relacional (>, <, ==, etc).");
    if (!coincidir({TipoToken::ID, TipoToken::NUMERO})) {
        throw error(verActual(), "Se esperaba ID o NUMERO al final de la comparacion.");
    }
}

void AnalizadorSintactico::avanzar() {
    tokenAnterior = tokenActual;
    while (true) {
        tokenActual = lexer.siguienteToken();
        if (tokenActual.tipo != TipoToken::ERROR) break;
    }
}

Token AnalizadorSintactico::verActual() const {
    return tokenActual;
}

Token AnalizadorSintactico::verAnterior() const {
    return tokenAnterior;
}

bool AnalizadorSintactico::esFin() const {
    return verActual().tipo == TipoToken::FIN_DE_ARCHIVO;
}

bool AnalizadorSintactico::verificar(TipoToken tipo) const {
    if (esFin()) return false;
    return verActual().tipo == tipo;
}

bool AnalizadorSintactico::coincidir(const std::vector<TipoToken>& tipos) {
    for (TipoToken tipo : tipos) {
        if (verificar(tipo)) {
            avanzar();
            return true;
        }
    }
    return false;
}

Token AnalizadorSintactico::consumir(TipoToken tipo, const std::string& mensaje) {
    if (verificar(tipo)) {
        avanzar();
        return verAnterior();
    }
    throw error(verActual(), mensaje);
}

AnalizadorSintactico::ErrorParse AnalizadorSintactico::error(const Token& token, const std::string& mensaje) {
    return ErrorParse(mensaje);
}

void AnalizadorSintactico::sincronizar(TipoToken recoveryTag) {
    avanzar();
    while (!esFin()) {
        if (verAnterior().tipo == TipoToken::ET_CERRAR) { 
            if (verificar(TipoToken::ET_ABRIR) && 
                lexer.ver().tipo == TipoToken::ET_DIAGONAL &&
                lexer.verSiguiente().tipo == recoveryTag)
            {
                return;
            }
        }
        avanzar();
    }
}

int main() {
    std::string rutaBase = "C:\\Users\\alema\\OneDrive\\Documentos\\Proyecto Automatas\\";
    
    std::string nombreArchivo;
    std::cout << "Ingrese el nombre del archivo (ej. entrada.txt): ";
    std::getline(std::cin, nombreArchivo);

    std::string rutaCompleta = rutaBase + nombreArchivo;

    std::ifstream archivo(rutaCompleta);
    if (!archivo.is_open()) {
        std::cerr << "Error: No se pudo abrir el archivo en: " << rutaCompleta << "\n";
        return 1;
    }

    std::stringstream buffer;
    buffer << archivo.rdbuf();
    std::string fuente = buffer.str();
    
    fuente += " "; 

    std::cout << "Validando archivo: " << rutaCompleta << "\n";
    
    Reporte reporte;

    AnalizadorLexico lexer(fuente, reporte);

    AnalizadorSintactico parser(lexer, reporte);
    parser.analizar(); 

    reporte.imprimir();

    return 0;
}