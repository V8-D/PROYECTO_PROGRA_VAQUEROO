#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <list>
#include <optional>
#include <random>
#include <string>
#include <algorithm>
// Tamaño de la ventana. Constantes, no cambian durante el juego.
constexpr unsigned ANCHO = 800;
constexpr unsigned ALTO  = 400;


// ===================== BALANCE =====================
// Todos los números que se ajustan jugando, en un solo sitio.
// Son valores de prueba: se cambian aquí y no se buscan por el código.
namespace Balance
{
    const float CAMPANA_MIN = 3.f;
    const float CAMPANA_MAX = 8.f;

    const int RONDAS_IA = 5;
    const int RONDAS_MULTI = 3;

    // Dificultad de la IA
    const float IA_REACCION_MIN = 0.70f;
    const float IA_REACCION_MAX = 0.30f;

    const float IA_FALTA_MIN = 0.25f;
    const float IA_FALTA_MAX = 0.02f;

    const float IA_PRECISION_MIN = 0.45f;
    const float IA_PRECISION_MAX = 0.90f;

    const float IA_TIEMPO_APUNTADO_MIN = 1.20f;
    const float IA_TIEMPO_APUNTADO_MAX = 0.55f;
    const float TIEMPO_RESULTADO = 1.5f;
}

// ===================== ANIMACION =====================
// Una animación = un sprite + los datos de su hoja de cuadros.
struct Animacion
{
    sf::Sprite sprite;
    int cuadros;       // cuántos cuadros tiene la hoja
    int ancho;         // ancho de UN cuadro, en píxeles
    int alto;          // alto de UN cuadro, en píxeles
    float fps;         // cuadros por segundo
    float tiempo = 0.f;
    bool repetir;      // true para espera, false para desenfunde
    bool finalizada = false;

    Animacion(const sf::Texture& textura, int cuadros, int ancho, int alto,
              float fps, bool repetir = true)
        : sprite(textura), cuadros(cuadros), ancho(ancho), alto(alto),
          fps(fps), repetir(repetir)
    {
        sprite.setTextureRect(sf::IntRect({0, 0}, {ancho, alto}));
        sprite.setOrigin({ancho / 2.f, static_cast<float>(alto)});   // el punto de referencia son los pies
    }

   // ===================== ACTUALIZAR =====================
// Actualiza el juego según la pantalla en la que se encuentre.
void actualizar(Juego& juego, float dt)
{
    switch (juego.pantalla)
    {
        case Pantalla::Menu:
        {
            // El menú espera la selección del jugador.
            // Los controles se procesan mediante controlesMenu().
            break;
        }

        case Pantalla::Jugando:
        {
            // Actualiza el duelo, los controles, la IA,
            // las rondas, las miras y los personajes.
            actualizarDuelo(juego, dt);

            // Si la partida terminó, mostrar la pantalla final.
            if (juego.partida.terminada)
            {
                juego.pantalla = Pantalla::FinPartida;
            }

            break;
        }

        case Pantalla::FinPartida:
        {
            // Mantiene la pantalla de resultados.
            // Los controles para volver al menú se procesan
            // mediante controlesFin().
            break;
        }
    }

    // Actualiza los sonidos y la música en cualquier pantalla.
    sonido(juego);
}
    void reiniciar()
    {
        tiempo = 0.f;
        finalizada = false;
        sprite.setTextureRect(sf::IntRect({0, 0}, {ancho, alto}));
    }

    bool terminada() const
    {
        return finalizada;
    }

    // Deja la hoja en el último cuadro, por ejemplo, si el jugador dispara antes de acabar la animación.
    void mostrarUltimoCuadro()
    {
        if (cuadros <= 0)
            return;

        finalizada = true;
        tiempo = static_cast<float>(cuadros - 1) / fps;
        sprite.setTextureRect(sf::IntRect({(cuadros - 1) * ancho, 0}, {ancho, alto}));
    }
};


// ===================== RECURSOS =====================
// Todas las imágenes y la fuente, cargadas una sola vez. (Los sonidos viven en Audio, más abajo.)
struct Recursos
{
    sf::Texture fondo;
    sf::Texture vaqueroEspera;
    sf::Texture esqueletoEspera;
    sf::Texture vaqueroDraw;
    sf::Texture esqueletoDraw;

    // --- Parte C ---
    sf::Font fuente;                                  // la letra de los textos (marcador, mensajes, menú)

    bool cargar()
    {
        if (!fondo.loadFromFile("assets/fondo.jpeg"))
        {
            std::cerr << "No se pudo cargar assets/fondo.jpeg\n";
            return false;
        }
        if (!vaqueroEspera.loadFromFile("assets/vaquero_espera.png"))
        {
            std::cerr << "No se pudo cargar assets/vaquero_espera.png\n";
            return false;
        }
        if (!esqueletoEspera.loadFromFile("assets/esqueleto_espera.png"))
        {
            std::cerr << "No se pudo cargar assets/esqueleto_espera.png\n";
            return false;
        }
        if (!vaqueroDraw.loadFromFile("assets/vaquero_draw.png"))
        {
            std::cerr << "No se pudo cargar assets/vaquero_draw.png\n";
            return false;
        }
        if (!esqueletoDraw.loadFromFile("assets/esqueleto_draw.png"))
        {
            std::cerr << "No se pudo cargar assets/esqueleto_draw.png\n";
            return false;
        }

        // Las hojas de desenfunde tienen una sola fila de cuadros de 128 x 128.
        // El número de cuadros se calcula con el ancho real de cada PNG.
        const sf::Vector2u tamVaquero = vaqueroDraw.getSize();
        const sf::Vector2u tamEsqueleto = esqueletoDraw.getSize();

        if (tamVaquero.y != 128u || tamVaquero.x < 128u || tamVaquero.x % 128u != 0u)
        {
            std::cerr << "La hoja assets/vaquero_draw.png debe tener una fila de cuadros de 128 x 128.\n";
            return false;
        }
        if (tamEsqueleto.y != 128u || tamEsqueleto.x < 128u || tamEsqueleto.x % 128u != 0u)
        {
            std::cerr << "La hoja assets/esqueleto_draw.png debe tener una fila de cuadros de 128 x 128.\n";
            return false;
        }

        if (!fuente.openFromFile("assets/mensajes_letras.ttf"))
        {
            std::cerr << "No se pudo cargar assets/mensajes_letras.ttf\n";
            return false;
        }

        return true;
    }
};


// ===================== SONIDO: EFECTOS Y MUSICA =====================
// (Parte C) Está aquí arriba porque Juego necesita conocer el tipo Audio.
// Los sonidos puntuales que pide el resto del juego.
enum class Efecto { Campana, Disparo, Falta, Victoria };

namespace AjustesAudio
{
    constexpr float VOLUMEN_EFECTOS = 80.f;   // de 0 a 100
    constexpr float VOLUMEN_MUSICA  = 35.f;   // de 0 a 100
    constexpr bool  MUSICA_ACTIVA   = true;   // false = sin música (útil mientras se prueba)
}

// Guarda todo lo que suena. Vive dentro de Juego (juego.audio).
// Para pedir un sonido desde las reglas:  juego.audio.reproducir(Efecto::Disparo);
struct Audio
{
    // Un SoundBuffer es el sonido ya cargado en memoria. Se declaran ANTES que la lista
    // de sonidos que los usan, para que al cerrar el juego se destruyan en el orden correcto.
    sf::SoundBuffer bufCampana;
    sf::SoundBuffer bufDisparo;
    sf::SoundBuffer bufFalta;
    sf::SoundBuffer bufVictoria;
    sf::Music musica;                 // la música se lee del archivo poco a poco (no se carga entera)
    bool hayMusica = false;
    std::list<sf::Sound> sonando;     // los sonidos que están sonando ahora mismo

    // Carga los archivos. Si falta alguno, avisa en la consola y el juego sigue sin ese sonido.
    void cargar()
    {
        cargarEfecto(bufCampana,  "assets/campana.wav");
        cargarEfecto(bufDisparo,  "assets/disparo.wav");
        cargarEfecto(bufFalta,    "assets/falta.wav");
        cargarEfecto(bufVictoria, "assets/victoria.wav");

        if (AjustesAudio::MUSICA_ACTIVA)
        {
            if (musica.openFromFile("assets/musica.ogg"))
            {
                hayMusica = true;
                musica.setLooping(true);                        // que se repita sin parar
                musica.setVolume(AjustesAudio::VOLUMEN_MUSICA);
            }
            else
                std::cout << "Audio: no se pudo abrir assets/musica.ogg\n";
        }
    }

    // Reproduce un efecto. Se crea un sf::Sound NUEVO cada vez, así dos disparos
    // seguidos pueden sonar a la vez sin cortarse.
    void reproducir(Efecto efecto)
    {
        sonando.emplace_back(bufferDe(efecto));
        sonando.back().setVolume(AjustesAudio::VOLUMEN_EFECTOS);
        sonando.back().play();
    }

    // Se llama en cada cuadro: borra los sonidos que ya terminaron y arranca la música.
    void actualizar()
    {
        sonando.remove_if([](const sf::Sound& sonido)
        {
            return sonido.getStatus() == sf::SoundSource::Status::Stopped;
        });

        if (hayMusica && musica.getStatus() != sf::SoundSource::Status::Playing)
            musica.play();
    }

private:
    void cargarEfecto(sf::SoundBuffer& buffer, const std::string& ruta)
    {
        if (!buffer.loadFromFile(ruta))
            std::cout << "Audio: no se pudo cargar " << ruta << "\n";
    }

    const sf::SoundBuffer& bufferDe(Efecto efecto) const
    {
        switch (efecto)
        {
            case Efecto::Campana:  return bufCampana;
            case Efecto::Disparo:  return bufDisparo;
            case Efecto::Falta:    return bufFalta;
            case Efecto::Victoria: return bufVictoria;
        }
        return bufDisparo;   // no debería llegar aquí
    }
};


// ===================== PERSONAJE =====================
// Un personaje reúne sus animaciones, su posición y hacia dónde mira.
// Solo es la IMAGEN: las reglas del jugador viven en Jugador (más abajo).
struct Personaje
{
    Animacion espera;                      // la animación de reposo
    Animacion desenfunde;                  // la hoja que se reproduce al sacar el revólver
    bool armaDesenfundada = false;
    bool animandoDesenfunde = false;

    Personaje(const sf::Texture& texEspera, int cuadrosEspera, int tamEspera,
              const sf::Texture& texDesenfunde, float escalaEspera, float escalaDesenfunde,
              float x, float y, bool voltear)
        : espera(texEspera, cuadrosEspera, tamEspera, tamEspera, 8.f),
          desenfunde(texDesenfunde,
                     static_cast<int>(texDesenfunde.getSize().x / 128u),
                     128, 128, 8.f, false)
    {
        espera.sprite.setScale({voltear ? -escalaEspera : escalaEspera, escalaEspera});
        desenfunde.sprite.setScale({voltear ? -escalaDesenfunde : escalaDesenfunde,
                                    escalaDesenfunde});
        espera.sprite.setPosition({x, y});
        desenfunde.sprite.setPosition({x, y});
    }

    void actualizar(float dt)
    {
        if (armaDesenfundada)
        {
            if (animandoDesenfunde)
            {
                desenfunde.actualizar(dt);
                if (desenfunde.terminada())
                    animandoDesenfunde = false;
            }
        }
        else
            espera.actualizar(dt);
    }

    void dibujar(sf::RenderWindow& window)
    {
        if (armaDesenfundada)
            window.draw(desenfunde.sprite);
        else
            window.draw(espera.sprite);
    }

    // Órdenes que recibe desde las reglas del juego:
    void desenfundar()
    {
        if (armaDesenfundada)
            return;

        armaDesenfundada = true;
        animandoDesenfunde = true;
        desenfunde.reiniciar();
    }

    void disparar()
    {
        if (armaDesenfundada)
        {
            // El arma queda completamente fuera de la funda mientras se resuelve la ronda.
            desenfunde.mostrarUltimoCuadro();
            animandoDesenfunde = false;
        }
    }

    void herido() { /* Todavía no hay una hoja de animación para el impacto. */ }

    void reiniciar()
    {
        armaDesenfundada = false;
        animandoDesenfunde = false;
        espera.reiniciar();
        desenfunde.reiniciar();
    }
};


// ===================== TIPOS BASICOS =====================
// Las "pantallas" de la aplicación. No confundir con EstadoRonda (una sola ronda).
enum class Pantalla { Menu, Jugando, FinPartida };

// Los dos modos del menú.
enum class Modo { ContraIA, Multijugador };

// En qué momento está UNA ronda.
enum class EstadoRonda { Esperando, Campana, Resultado };

// Qué está haciendo cada duelista.
enum class EstadoDuelista { Espera, Desenfundando, Apuntando, Disparo, Herido };


// ===================== ORDEN (ENTRADA) =====================
// Lo que un jugador quiere hacer en este cuadro. La rellena el MANDO o la IA,
// y el resto del código no distingue quién la escribió.
struct Orden
{
    bool desenfundar = false;
    bool disparar = false;
    sf::Vector2f stick{0.f, 0.f};   // hacia dónde mueve la mira (-1 a 1 en cada eje)
};


// ===================== MIRA =====================
// La cruz que cada jugador mueve con el stick hacia su rival.

struct Mira
{
    sf::Vector2f posicion{0.f, 0.f};
};

// Actualiza el movimiento de la mira.
void actualizarMira(Mira& mira, sf::Vector2f stick, float dt)
{
    constexpr float VELOCIDAD = 420.f;
    constexpr float MARGEN = 12.f;

    // Mover la cruz según la dirección del stick.
    mira.posicion.x += stick.x * VELOCIDAD * dt;
    mira.posicion.y += stick.y * VELOCIDAD * dt;

    // Evitar que la mira salga de la ventana.
    mira.posicion.x = std::clamp(
        mira.posicion.x,
        MARGEN,
        static_cast<float>(ANCHO) - MARGEN
    );

    mira.posicion.y = std::clamp(
        mira.posicion.y,
        MARGEN,
        static_cast<float>(ALTO) - MARGEN
    );
}

// Dibuja la cruz de apuntado.
void dibujarMira(sf::RenderWindow& window, const Mira& mira)
{
    constexpr float TAMANO = 12.f;
    constexpr float GROSOR = 2.f;
    constexpr float RADIO = 3.f;

    sf::Color color(255, 50, 40);

    // Línea horizontal.
    sf::RectangleShape horizontal(
        {TAMANO * 2.f, GROSOR}
    );

    horizontal.setOrigin({TAMANO, GROSOR / 2.f});
    horizontal.setPosition(mira.posicion);
    horizontal.setFillColor(color);

    // Línea vertical.
    sf::RectangleShape vertical(
        {GROSOR, TAMANO * 2.f}
    );

    vertical.setOrigin({GROSOR / 2.f, TAMANO});
    vertical.setPosition(mira.posicion);
    vertical.setFillColor(color);

    // Círculo central.
    sf::CircleShape centro(RADIO);

    centro.setOrigin({RADIO, RADIO});
    centro.setPosition(mira.posicion);
    centro.setFillColor(sf::Color::Transparent);
    centro.setOutlineColor(color);
    centro.setOutlineThickness(1.5f);

    // Dibujar todos los elementos.
    window.draw(horizontal);
    window.draw(vertical);
    window.draw(centro);
}

// ===================== JUGADOR =====================
// Las reglas de cada duelista (el dibujo está en Personaje).
struct Jugador
{
    EstadoDuelista estado = EstadoDuelista::Espera;
    Orden orden;                    // lo que quiere hacer este cuadro
    Mira mira;
    float tiempoDesenfunde = 0.f;   // cuánto tardó en sacar el revólver tras la campana (solo informativo)
    bool esIA = false;              // true si lo controla la máquina
};
// ===================== RONDA =====================
// Las reglas de UN duelo: espera aleatoria, campana, quién ganó. Aquí no se dibuja nada.
struct Ronda
{
    EstadoRonda estado = EstadoRonda::Esperando;
    float tiempoParaCampana = 0.f;    // segundos que faltan para la campana
    float tiempoDesdeCampana = 0.f;   // segundos desde que sonó
    float tiempoTranscurrido = 0.f;
    float tiempoMostrandoResultado = 0.f;
    int ganador = -1;                 // -1 nadie todavía, 0 vaquero, 1 esqueleto
    bool falta[2] = {false, false};   // true si disparó antes de la campana
    std::mt19937 generador;           // generador aleatorio propio de esta ronda

    // TODO: tiempo de reacción de cada jugador

    Ronda()
        : generador(std::random_device{}())
    {
        std::uniform_real_distribution<float> distribucion(
            Balance::CAMPANA_MIN,
            Balance::CAMPANA_MAX
        );

        tiempoParaCampana = distribucion(generador);
    }
};
// ===================== PARTIDA =====================
// Lo que dura más que una ronda: el modo, las rondas y el marcador.
struct Partida
{
    Modo modo = Modo::ContraIA;
    int rondaActual = 1;
    int rondasTotales = Balance::RONDAS_IA;
    int victorias[2] = {0, 0};        // rondas ganadas por cada jugador
    bool terminada = false;
    int ganador = -1;                 // -1 nadie, 0 vaquero, 1 esqueleto
};

// ===================== IA =====================
// El "cerebro" del jugador 1 cuando juega la máquina. Escribe una Orden, igual que un mando.


struct CerebroIA
{
    float tiempoReaccion = Balance::IA_REACCION_MIN;
    float probabilidadFalta = Balance::IA_FALTA_MIN;
    float precision = Balance::IA_PRECISION_MIN;

    float tiempoApuntando = 0.f;
    float tiempoObjetivoApuntado = Balance::IA_TIEMPO_APUNTADO_MIN;

    bool faltaEvaluada = false;
};


// Cada ronda es más difícil: reacciona antes, se adelanta menos y apunta mejor.

CerebroIA crearIA(int rondaActual)
{
    CerebroIA ia;

    if (rondaActual < 1)
        rondaActual = 1;

    if (rondaActual > Balance::RONDAS_IA)
        rondaActual = Balance::RONDAS_IA;

    float progreso =
        (rondaActual - 1) / static_cast<float>(Balance::RONDAS_IA - 1);

    ia.tiempoReaccion =
        Balance::IA_REACCION_MIN -
        (Balance::IA_REACCION_MIN - Balance::IA_REACCION_MAX) * progreso;

    ia.probabilidadFalta =
        Balance::IA_FALTA_MIN -
        (Balance::IA_FALTA_MIN - Balance::IA_FALTA_MAX) * progreso;

    ia.precision =
        Balance::IA_PRECISION_MIN +
        (Balance::IA_PRECISION_MAX - Balance::IA_PRECISION_MIN) * progreso;

    ia.tiempoObjetivoApuntado =
        Balance::IA_TIEMPO_APUNTADO_MIN -
        (Balance::IA_TIEMPO_APUNTADO_MIN - Balance::IA_TIEMPO_APUNTADO_MAX) * progreso;

    return ia;
}


// ===================== BALA =====================
struct Bala
{
    bool activa = false;
    sf::Vector2f posicion{0.f, 0.f};
    // TODO: sprite o humo, dirección, quién disparó
};

// ¿La mira estaba sobre el rival cuando se disparó?
bool hayImpacto(const Mira& mira, const Personaje& objetivo)
{
    // TODO: comparar la posición de la mira con la zona del rival
    return false;
}


// ===================== JUEGO =====================
// Todo lo que existe en la partida, junto en un solo sitio.
struct Juego
{
    const Recursos& recursos;         // Parte C: para que la interfaz alcance la fuente
    sf::Sprite fondo;
    Personaje vaquero;
    Personaje esqueleto;
    Ronda ronda;
    Partida partida;
    Jugador jugadores[2];             // 0 = vaquero (derecha), 1 = esqueleto (izquierda)
    CerebroIA ia;
    Bala bala;
    Audio audio;                      // Parte C: efectos y música
    // Pantalla con la que arranca el juego. Para probar el duelo SIN pasar por el menú,
    // cámbiala a Pantalla::Jugando (acuérdate de devolverla a Menu).
    Pantalla pantalla = Pantalla::Menu;
    int opcionMenu = 0;               // 0 = contra la IA, 1 = multijugador local

    Juego(const Recursos& r)
        : recursos(r),
          fondo(r.fondo),
          // Personaje(textura espera, cuadros, tamaño espera, textura draw,
          //           escala espera, escala draw, x, y, voltear)
          // Vaquero: lado DERECHO (5 cuadros de espera de 128x128).
          vaquero(r.vaqueroEspera, 5, 128, r.vaqueroDraw, 2.f, 2.f, 580.f, 360.f, false),
          // Esqueleto: lado IZQUIERDO (4 cuadros de espera de 768x768).
          // Su hoja draw es de 128x128, por eso usa escala 2 para conservar el tamaño visual.
          esqueleto(r.esqueletoEspera, 4, 768, r.esqueletoDraw,
                    1.f / 3.f, 2.f, 220.f, 360.f, false)
    {
        // Escala el fondo para que llene la ventana, sea del tamaño que sea
        sf::Vector2u tam = r.fondo.getSize();
        fondo.setScale({static_cast<float>(ANCHO) / tam.x, static_cast<float>(ALTO) / tam.y});

        audio.cargar();                                   // Parte C
    }
};

// ===================== FLUJO ENTRE PANTALLAS =====================
// Los cambios grandes: del menú a jugar, de una ronda a la siguiente, del final al menú.
void nuevaRonda(Juego& juego)
{
    juego.ronda = Ronda();

    juego.bala = Bala();

    for (int i = 0; i < 2; i++)
    {
        juego.jugadores[i].estado = EstadoDuelista::Espera;
        juego.jugadores[i].orden = Orden();
        juego.jugadores[i].mira = Mira();
        juego.jugadores[i].tiempoDesenfunde = 0.f;
    }

    juego.vaquero.reiniciar();
    juego.esqueleto.reiniciar();

    if (juego.partida.modo == Modo::ContraIA)
    {
    juego.ia = crearIA(juego.partida.rondaActual);
    }
}

void nuevaPartida(Juego& juego, Modo modo)
{
    juego.partida = Partida();

    juego.partida.modo = modo;

    if (modo == Modo::ContraIA)
    {
        juego.partida.rondasTotales = Balance::RONDAS_IA;
        juego.jugadores[1].esIA = true;
    }
    else
    {
        juego.partida.rondasTotales = Balance::RONDAS_MULTI;
        juego.jugadores[1].esIA = false;
    }

    juego.jugadores[0].esIA = false;

    juego.pantalla = Pantalla::Jugando;

    nuevaRonda(juego);
}

void cerrarRonda(Juego& juego)
{
    if (juego.partida.terminada)
        return;

    if (juego.ronda.estado != EstadoRonda::Resultado)
        return;

    int ganador = juego.ronda.ganador;

    if (ganador == 0 || ganador == 1)
        juego.partida.victorias[ganador]++;

    bool fin = false;

    if (juego.partida.modo == Modo::Multijugador)
    {
        if (juego.partida.victorias[0] >= 2 ||
            juego.partida.victorias[1] >= 2 ||
            juego.partida.rondaActual >= Balance::RONDAS_MULTI)
        {
            if (juego.partida.victorias[0] > juego.partida.victorias[1])
                juego.partida.ganador = 0;
            else if (juego.partida.victorias[1] > juego.partida.victorias[0])
                juego.partida.ganador = 1;
            else
                juego.partida.ganador = -1;

            fin = true;
        }
    }
    else
    {
        if (juego.partida.rondaActual >= juego.partida.rondasTotales)
        {
            if (juego.partida.victorias[0] > juego.partida.victorias[1])
                juego.partida.ganador = 0;
            else if (juego.partida.victorias[1] > juego.partida.victorias[0])
                juego.partida.ganador = 1;
            else
                juego.partida.ganador = -1;

            fin = true;
        }
    }

    if (fin)
    {
        juego.partida.terminada = true;
        juego.pantalla = Pantalla::FinPartida;
    }
    else
    {
        juego.partida.rondaActual++;
        nuevaRonda(juego);
    }
}

void volverAlMenu(Juego& juego)
{
    juego.pantalla = Pantalla::Menu;

    juego.jugadores[0].orden = Orden();
    juego.jugadores[1].orden = Orden();
}
// ===================== RONDA: REGLAS =====================
// Solo las reglas. No dibuja, ni suena, ni lee teclas.
// (Para pedir un sonido se usa juego.audio.reproducir(Efecto::...), de la parte C.)

void registrarDesenfunde(Juego& juego, int jugador)
{
    if (juego.ronda.estado == EstadoRonda::Resultado)
        return;

    if (juego.jugadores[jugador].estado != EstadoDuelista::Espera)
        return;

    if (juego.ronda.estado == EstadoRonda::Esperando)
    {
        juego.ronda.falta[jugador] = true;
        juego.ronda.ganador = 1 - jugador;
        juego.ronda.estado = EstadoRonda::Resultado;

        if (jugador == 0)
            juego.vaquero.herido();
        else
            juego.esqueleto.herido();

        juego.audio.reproducir(Efecto::Falta);
        juego.audio.reproducir(Efecto::Victoria);

        std::cout << "FALTA: Jugador " << jugador
                  << " desenfundo antes de la campana." << std::endl;

        std::cout << "Tiempo antes de la falta: "
                  << juego.ronda.tiempoTranscurrido * 1000.f
                  << " ms." << std::endl;

        std::cout << "Ganador de la ronda: Jugador "
                  << juego.ronda.ganador << std::endl;
    }
    else if (juego.ronda.estado == EstadoRonda::Campana)
    {
        juego.jugadores[jugador].tiempoDesenfunde =
            juego.ronda.tiempoDesdeCampana;

        juego.jugadores[jugador].estado =
            EstadoDuelista::Desenfundando;

        if (jugador == 0)
            juego.vaquero.desenfundar();
        else
            juego.esqueleto.desenfundar();

        std::cout << "Jugador " << jugador
                  << " desenfundo en "
                  << juego.jugadores[jugador].tiempoDesenfunde * 1000.f
                  << " ms." << std::endl;
    }
}

void registrarDisparo(Juego& juego, int jugador)
{
    if (juego.ronda.estado == EstadoRonda::Resultado)
        return;

    if (juego.jugadores[jugador].estado != EstadoDuelista::Desenfundando &&
        juego.jugadores[jugador].estado != EstadoDuelista::Apuntando)
        return;

    juego.jugadores[jugador].estado = EstadoDuelista::Disparo;

    bool impacto = false;

    if (jugador == 0)
    {
        impacto = hayImpacto(juego.jugadores[0].mira, juego.esqueleto);
        juego.vaquero.disparar();
    }
    else
    {
        impacto = hayImpacto(juego.jugadores[1].mira, juego.vaquero);
        juego.esqueleto.disparar();
    }

    juego.audio.reproducir(Efecto::Disparo);

    std::cout << "Jugador " << jugador << " disparo." << std::endl;

    if (impacto)
    {
        juego.ronda.ganador = jugador;
        juego.ronda.estado = EstadoRonda::Resultado;

        if (jugador == 0)
            juego.esqueleto.herido();
        else
            juego.vaquero.herido();

        juego.audio.reproducir(Efecto::Victoria);

        std::cout << "IMPACTO!" << std::endl;
        std::cout << "Ganador de la ronda: Jugador "
                  << juego.ronda.ganador << std::endl;

        std::cout << "Tiempo de desenfunde: "
                  << juego.jugadores[jugador].tiempoDesenfunde * 1000.f
                  << " ms." << std::endl;
    }
    else
    {
        std::cout << "El disparo fallo." << std::endl;
    }
}


void actualizarRonda(Ronda& ronda, float dt)
{
    if (ronda.estado == EstadoRonda::Esperando)
    {
        ronda.tiempoTranscurrido += dt;
        ronda.tiempoParaCampana -= dt;

        if (ronda.tiempoParaCampana <= 0.f)
        {
            ronda.estado = EstadoRonda::Campana;
            ronda.tiempoDesdeCampana = 0.f;

            std::cout << "Campana" << std::endl;
        }
    }
    else if (ronda.estado == EstadoRonda::Campana)
    {
        ronda.tiempoTranscurrido += dt;
        ronda.tiempoDesdeCampana += dt;
    }
}

// ===================== IA: DECISIONES =====================

void decidirIA(Juego& juego, float dt)
{
    Jugador& ia = juego.jugadores[1];

    if (!ia.esIA || juego.partida.modo != Modo::ContraIA)
        return;

    if (juego.ronda.estado == EstadoRonda::Resultado)
        return;

    // Decidir si la IA cometerá una falta.
    if (juego.ronda.estado == EstadoRonda::Esperando)
    {
        if (!juego.ia.faltaEvaluada)
        {
            std::uniform_real_distribution<float> distribucion(0.f, 1.f);

            float resultado = distribucion(juego.ronda.generador);

            if (resultado < juego.ia.probabilidadFalta)
                ia.orden.desenfundar = true;

            juego.ia.faltaEvaluada = true;
        }
    }

    // Esperar el tiempo de reacción después de la campana.
    if (juego.ronda.estado == EstadoRonda::Campana)
    {
        if (ia.estado == EstadoDuelista::Espera)
        {
            if (juego.ronda.tiempoDesdeCampana >= juego.ia.tiempoReaccion)
                ia.orden.desenfundar = true;
        }
    }

    // Apuntar y disparar después de desenfundar.
    if (ia.estado == EstadoDuelista::Desenfundando ||
        ia.estado == EstadoDuelista::Apuntando)
    {
        juego.ia.tiempoApuntando += dt;

        ia.orden.stick = {1.f, 0.f};

        if (juego.ia.tiempoApuntando >= juego.ia.tiempoObjetivoApuntado)
            ia.orden.disparar = true;
    }
}

// ===================== CONTROLES =====================
// Traduce teclas y botones del mando en órdenes. Los BOTONES llegan como eventos;
// el STICK se lee cada cuadro (más abajo, en leerSticks).

// Ajustes de los controles. Aquí se cambia qué botón hace qué.
namespace AjustesControles
{
    constexpr bool  DEPURAR_BOTONES = true;    // true: escribe en la consola cada botón o tecla que se pulsa
    constexpr bool  DEPURAR_STICK   = false;   // true: escribe el stick mientras se mueve (salen muchas líneas)
    constexpr float ZONA_MUERTA     = 20.f;    // el stick va de -100 a 100: por debajo de esto se ignora

    // Números de botón de los mandos PS4 y PS5 (los que usa el equipo):
    // 1 = X (cruz), 7 = R2. Si usas otro mando, compruébalos con la consola.
    constexpr unsigned BOTON_DESENFUNDAR = 1;    // X
    constexpr unsigned BOTON_DISPARAR    = 7;    // R2

    constexpr unsigned BOTON_CONFIRMAR = 1;      // botón para aceptar en los menús (X)
    constexpr float    UMBRAL_MENU     = 50.f;   // cuánto hay que empujar el stick (de 0 a 100) para moverse en el menú
}

// Anota que el jugador quiere desenfundar. Si es la IA, no hace nada.
void pedirDesenfundar(Juego& juego, unsigned jugador)
{
    if (jugador > 1 || juego.jugadores[jugador].esIA)
        return;
    juego.jugadores[jugador].orden.desenfundar = true;
    if (AjustesControles::DEPURAR_BOTONES)
        std::cout << "Jugador " << jugador << ": desenfundar\n";
}

// Anota que el jugador quiere disparar. Si es la IA, no hace nada.
void pedirDisparo(Juego& juego, unsigned jugador)
{
    if (jugador > 1 || juego.jugadores[jugador].esIA)
        return;
    juego.jugadores[jugador].orden.disparar = true;
    if (AjustesControles::DEPURAR_BOTONES)
        std::cout << "Jugador " << jugador << ": disparar\n";
}

// Convierte el valor de un eje (de -100 a 100) en uno de -1 a 1,
// ignorando lo que queda cerca del centro (el stick nunca está exactamente en 0).
float ejeConZonaMuerta(float valor)
{
    if (std::abs(valor) < AjustesControles::ZONA_MUERTA)
        return 0.f;
    return valor / 100.f;
}

// Un "stick" falso hecho con teclas, para probar sin mando.
// Jugador 0 (vaquero): flechas. Jugador 1 (esqueleto): W A S D.
sf::Vector2f stickDeTeclado(unsigned jugador)
{
    using Tecla = sf::Keyboard::Key;
    Tecla izquierda = (jugador == 0) ? Tecla::Left  : Tecla::A;
    Tecla derecha   = (jugador == 0) ? Tecla::Right : Tecla::D;
    Tecla arriba    = (jugador == 0) ? Tecla::Up    : Tecla::W;
    Tecla abajo     = (jugador == 0) ? Tecla::Down  : Tecla::S;

    sf::Vector2f stick{0.f, 0.f};
    if (sf::Keyboard::isKeyPressed(izquierda)) stick.x -= 1.f;
    if (sf::Keyboard::isKeyPressed(derecha))   stick.x += 1.f;
    if (sf::Keyboard::isKeyPressed(arriba))    stick.y -= 1.f;
    if (sf::Keyboard::isKeyPressed(abajo))     stick.y += 1.f;
    return stick;
}

// Arranca la partida con la opción que está elegida en el menú.
void elegirOpcionMenu(Juego& juego)
{
    Modo modo = (juego.opcionMenu == 0) ? Modo::ContraIA : Modo::Multijugador;

    if (AjustesControles::DEPURAR_BOTONES)
        std::cout << "Menu: se eligio " << (juego.opcionMenu == 0 ? "contra la IA" : "multijugador local") << "\n";

    nuevaPartida(juego, modo);
}

void controlesMenu(Juego& juego, const sf::Event& evento)
{
    // ---- Stick de cualquier mando: empujar hacia arriba elige la opción 0, hacia abajo la opción 1 ----
    if (const auto* movido = evento.getIf<sf::Event::JoystickMoved>())
    {
        if (movido->axis == sf::Joystick::Axis::Y)
        {
            if (movido->position < -AjustesControles::UMBRAL_MENU)
                juego.opcionMenu = 0;
            else if (movido->position > AjustesControles::UMBRAL_MENU)
                juego.opcionMenu = 1;
        }
    }

    // ---- Botón de aceptar del mando ----
    if (const auto* boton = evento.getIf<sf::Event::JoystickButtonPressed>())
    {
        if (boton->button == AjustesControles::BOTON_CONFIRMAR)
            elegirOpcionMenu(juego);
    }

    // ---- Teclado ----
    if (const auto* tecla = evento.getIf<sf::Event::KeyPressed>())
    {
        switch (tecla->code)
        {
            case sf::Keyboard::Key::Up:
            case sf::Keyboard::Key::W:
                juego.opcionMenu = 0;
                break;

            case sf::Keyboard::Key::Down:
            case sf::Keyboard::Key::S:
                juego.opcionMenu = 1;
                break;

            case sf::Keyboard::Key::Enter:
            case sf::Keyboard::Key::Space:
                elegirOpcionMenu(juego);
                break;

            default:
                break;
        }
    }
}

void controlesDuelo(Juego& juego, const sf::Event& evento)
{
    // ---- Mandos ----
    if (const auto* conectado = evento.getIf<sf::Event::JoystickConnected>())
    {
        if (AjustesControles::DEPURAR_BOTONES)
            std::cout << "Mando " << conectado->joystickId << " conectado\n";
    }

    if (const auto* boton = evento.getIf<sf::Event::JoystickButtonPressed>())
    {
        if (AjustesControles::DEPURAR_BOTONES)
            std::cout << "Mando " << boton->joystickId << " - boton " << boton->button << "\n";

        // El mando 0 es el jugador 0 (vaquero) y el mando 1 es el jugador 1 (esqueleto)
        if (boton->button == AjustesControles::BOTON_DESENFUNDAR)
            pedirDesenfundar(juego, boton->joystickId);
        else if (boton->button == AjustesControles::BOTON_DISPARAR)
            pedirDisparo(juego, boton->joystickId);
    }

    // ---- Teclado (respaldo para probar sin mandos) ----
    if (const auto* tecla = evento.getIf<sf::Event::KeyPressed>())
    {
        switch (tecla->code)
        {
            // Jugador 0 (vaquero)
            case sf::Keyboard::Key::Enter:  pedirDesenfundar(juego, 0); break;
            case sf::Keyboard::Key::RShift: pedirDisparo(juego, 0);     break;
            // Jugador 1 (esqueleto)
            case sf::Keyboard::Key::Space:  pedirDesenfundar(juego, 1); break;
            case sf::Keyboard::Key::LShift: pedirDisparo(juego, 1);     break;
            default: break;
        }
    }
}

void controlesFin(Juego& juego, const sf::Event& evento)
{
    bool volver = false;

    if (const auto* boton = evento.getIf<sf::Event::JoystickButtonPressed>())
        volver = (boton->button == AjustesControles::BOTON_CONFIRMAR);

    if (const auto* tecla = evento.getIf<sf::Event::KeyPressed>())
        volver = (tecla->code == sf::Keyboard::Key::Enter || tecla->code == sf::Keyboard::Key::Space);

    if (volver)
        volverAlMenu(juego);
}

void controles(Juego& juego, const sf::Event& evento)
{
    switch (juego.pantalla)
    {
        case Pantalla::Menu:      controlesMenu(juego, evento);  break;
        case Pantalla::Jugando:   controlesDuelo(juego, evento); break;
        case Pantalla::FinPartida: controlesFin(juego, evento);  break;
    }
}

void leerSticks(Juego& juego)
{
    for (unsigned i = 0; i < 2; ++i)
    {
        Jugador& jugador = juego.jugadores[i];
        if (jugador.esIA)
            continue;                         // el stick de la IA lo escribe decidirIA

        sf::Vector2f stick{0.f, 0.f};

        // 1) Mando: si está conectado, se lee su stick izquierdo
        if (sf::Joystick::isConnected(i))
        {
            stick.x = ejeConZonaMuerta(sf::Joystick::getAxisPosition(i, sf::Joystick::Axis::X));
            stick.y = ejeConZonaMuerta(sf::Joystick::getAxisPosition(i, sf::Joystick::Axis::Y));
        }

        // 2) Si el mando no se mueve (o no hay mando), se prueba con el teclado
        if (stick.x == 0.f && stick.y == 0.f)
            stick = stickDeTeclado(i);

        jugador.orden.stick = stick;

        if (AjustesControles::DEPURAR_STICK && (stick.x != 0.f || stick.y != 0.f))
            std::cout << "Jugador " << i << " stick: " << stick.x << ", " << stick.y << "\n";
    }
}


// ===================== SONIDO =====================
// (Efecto y Audio están más arriba, después de RECURSOS, porque Juego los necesita.)
void sonido(Juego& juego)
{
    juego.audio.actualizar();
}


// ===================== INTERFAZ =====================

// Dibuja un texto con contorno negro (para que se lea sobre el fondo).
// ancla: 0 = la posición es el borde izquierdo, 0.5 = el centro, 1 = el borde derecho.
void dibujarTexto(sf::RenderWindow& window, const sf::Font& fuente, const std::string& contenido,
                  unsigned tamano, sf::Vector2f posicion, sf::Color color, float ancla)
{
    sf::Text texto(fuente, contenido, tamano);
    texto.setFillColor(color);
    texto.setOutlineColor(sf::Color::Black);
    texto.setOutlineThickness(3.f);

    sf::FloatRect caja = texto.getLocalBounds();
    texto.setOrigin({caja.position.x + caja.size.x * ancla, caja.position.y});
    texto.setPosition(posicion);
    window.draw(texto);
}

// Una capa negra semitransparente sobre todo el fondo, para que se lean los textos.
void dibujarVelo(sf::RenderWindow& window, std::uint8_t opacidad)
{
    sf::RectangleShape velo({static_cast<float>(ANCHO), static_cast<float>(ALTO)});
    velo.setFillColor(sf::Color(0, 0, 0, opacidad));
    window.draw(velo);
}

void interfazMenu(sf::RenderWindow& window, Juego& juego)
{
    const sf::Font& fuente = juego.recursos.fuente;

    dibujarVelo(window, 150);
    dibujarTexto(window, fuente, "DUELO", 72, {ANCHO / 2.f, 40.f}, sf::Color(240, 200, 80), 0.5f);

    // Las rondas salen de Balance, así que si la parte A las cambia, el menú se actualiza solo
    const std::string opciones[2] = {
        "CONTRA LA IA (" + std::to_string(Balance::RONDAS_IA) + " RONDAS)",
        "MULTIJUGADOR LOCAL (AL MEJOR DE " + std::to_string(Balance::RONDAS_MULTI) + ")"
    };

    for (int i = 0; i < 2; ++i)
    {
        bool elegida = (i == juego.opcionMenu);
        std::string texto = elegida ? "> " + opciones[i] : opciones[i];
        sf::Color color = elegida ? sf::Color(255, 220, 90) : sf::Color(200, 200, 200);
        dibujarTexto(window, fuente, texto, 24, {ANCHO / 2.f, 190.f + i * 60.f}, color, 0.5f);
    }

    dibujarTexto(window, fuente, "ARRIBA / ABAJO: ELEGIR     ENTER O BOTON X: ACEPTAR",
                 16, {ANCHO / 2.f, ALTO - 40.f}, sf::Color(220, 220, 220), 0.5f);
}

void interfazDuelo(sf::RenderWindow& window, Juego& juego)
{
    const sf::Font& fuente = juego.recursos.fuente;
    const Partida& partida = juego.partida;
    const Ronda& ronda = juego.ronda;

    // ---- Marcador, arriba: el esqueleto a la izquierda y el vaquero a la derecha, como en pantalla ----
    dibujarTexto(window, fuente, "ESQUELETO " + std::to_string(partida.victorias[1]),
                 22, {20.f, 12.f}, sf::Color::White, 0.f);
    dibujarTexto(window, fuente, "VAQUERO " + std::to_string(partida.victorias[0]),
                 22, {ANCHO - 20.f, 12.f}, sf::Color::White, 1.f);
    dibujarTexto(window, fuente,
                 "RONDA " + std::to_string(partida.rondaActual) + "/" + std::to_string(partida.rondasTotales),
                 22, {ANCHO / 2.f, 12.f}, sf::Color(240, 200, 80), 0.5f);

    // ---- Mensaje central, según el momento de la ronda ----
    std::string mensaje;
    unsigned tamano = 48;
    sf::Color color = sf::Color::White;

    switch (ronda.estado)
    {
        case EstadoRonda::Esperando:
            mensaje = "PREPARADOS...";
            color = sf::Color(230, 230, 230);
            break;

        case EstadoRonda::Campana:
            mensaje = "FUEGO!";
            tamano = 72;
            color = sf::Color(255, 70, 40);
            break;

        case EstadoRonda::Resultado:
            if (ronda.falta[0])           mensaje = "FALTA DEL VAQUERO";
            else if (ronda.falta[1])      mensaje = "FALTA DEL ESQUELETO";
            else if (ronda.ganador == 0)  mensaje = "GANA EL VAQUERO";
            else if (ronda.ganador == 1)  mensaje = "GANA EL ESQUELETO";
            color = sf::Color(255, 220, 90);
            break;
    }

    if (!mensaje.empty())
        dibujarTexto(window, fuente, mensaje, tamano, {ANCHO / 2.f, 90.f}, color, 0.5f);
}

void interfazFin(sf::RenderWindow& window, Juego& juego)
{
    const sf::Font& fuente = juego.recursos.fuente;
    const Partida& partida = juego.partida;

    dibujarVelo(window, 170);
    dibujarTexto(window, fuente, "FIN DE LA PARTIDA", 40, {ANCHO / 2.f, 50.f}, sf::Color(240, 200, 80), 0.5f);

    std::string ganador = "EMPATE";
    if (partida.ganador == 0)      ganador = "GANA EL VAQUERO";
    else if (partida.ganador == 1) ganador = "GANA EL ESQUELETO";
    dibujarTexto(window, fuente, ganador, 56, {ANCHO / 2.f, 130.f}, sf::Color(255, 220, 90), 0.5f);

    dibujarTexto(window, fuente,
                 "ESQUELETO " + std::to_string(partida.victorias[1]) + "  -  " +
                 std::to_string(partida.victorias[0]) + " VAQUERO",
                 28, {ANCHO / 2.f, 240.f}, sf::Color::White, 0.5f);

    dibujarTexto(window, fuente, "ENTER O BOTON X: VOLVER AL MENU",
                 16, {ANCHO / 2.f, ALTO - 40.f}, sf::Color(220, 220, 220), 0.5f);
}

void interfaz(sf::RenderWindow& window, Juego& juego)
{
    switch (juego.pantalla)
    {
        case Pantalla::Menu:      interfazMenu(window, juego);  break;
        case Pantalla::Jugando:   interfazDuelo(window, juego); break;
        case Pantalla::FinPartida: interfazFin(window, juego);  break;
    }
}


// ===================== ACTUALIZAR Y DIBUJAR =====================
// El orden de un cuadro del duelo: leer entradas -> IA -> reglas -> mira -> bala -> personajes.
void actualizarDuelo(Juego& juego, float dt)
{
    // Si la ronda terminó, esperar antes de pasar a la siguiente.
    if (juego.ronda.estado == EstadoRonda::Resultado)
    {
        juego.ronda.tiempoMostrandoResultado += dt;

        if (juego.ronda.tiempoMostrandoResultado >= Balance::TIEMPO_RESULTADO)
            cerrarRonda(juego);

        return;
    }

    // 1. Leer los sticks de los mandos.
    leerSticks(juego);

    // 2. La IA escribe sus órdenes.
    decidirIA(juego, dt);

    // 3. Procesar las órdenes de ambos jugadores.
    for (int i = 0; i < 2; i++)
    {
        if (juego.jugadores[i].orden.desenfundar)
            registrarDesenfunde(juego, i);

        if (juego.jugadores[i].orden.disparar)
            registrarDisparo(juego, i);
    }

    // 4. Actualizar el reloj de la ronda.
    EstadoRonda estadoAntes = juego.ronda.estado;
    actualizarRonda(juego.ronda, dt);
    if (estadoAntes == EstadoRonda::Esperando && juego.ronda.estado == EstadoRonda::Campana)
        juego.audio.reproducir(Efecto::Campana);   // Parte C: suena la campana al empezar ese estado

    // 5. Actualizar las miras.
    for (int i = 0; i < 2; i++)
    {
        actualizarMira(
            juego.jugadores[i].mira,
            juego.jugadores[i].orden.stick,
            dt
        );
    }

    // 6. Actualizar personajes.
    juego.vaquero.actualizar(dt);
    juego.esqueleto.actualizar(dt);

    // 8. Reiniciar los pulsos de las órdenes.
    for (int i = 0; i < 2; i++)
    {
        juego.jugadores[i].orden.desenfundar = false;
        juego.jugadores[i].orden.disparar = false;
    }
}
void actualizar(Juego& juego, float dt)
{
    switch (juego.pantalla)
    {
        case Pantalla::Menu:
            // TODO: actualizar elementos del menú.
            break;

        case Pantalla::Jugando:
            actualizarDuelo(juego, dt);
            break;

        case Pantalla::FinPartida:
            // TODO: actualizar elementos de la pantalla final.
            break;
    }
}
void dibujar(sf::RenderWindow& window, Juego& juego)
{
    window.clear(sf::Color(25, 25, 40));

    // Dibujar el fondo.
    window.draw(juego.fondo);

    if (juego.pantalla == Pantalla::Jugando)
    {
        // Dibujar personajes.
        juego.vaquero.dibujar(window);
        juego.esqueleto.dibujar(window);

        // Dibujar miras.
        dibujarMira(window, juego.jugadores[0].mira);
        dibujarMira(window, juego.jugadores[1].mira);

        // TODO: dibujar la bala cuando esté implementada.
    }

    // Dibujar la interfaz encima de los demás elementos.
    interfaz(window, juego);

    window.display();
}
// ===================== VENTANA (bucle del juego) =====================
void ventana()
{
    sf::RenderWindow window(sf::VideoMode({ANCHO, ALTO}), "Duelo");
    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false);     // Parte C: mantener una tecla pulsada no repite la orden

    Recursos recursos;
    if (!recursos.cargar())
        return;                            // si falta una imagen o la fuente, el programa se cierra
    Juego juego(recursos);

    sf::Clock reloj;

    while (window.isOpen())
    {
        while (const std::optional evento = window.pollEvent())
        {
            if (evento->is<sf::Event::Closed>())
                window.close();
            controles(juego, *evento);
        }

        float dt = reloj.restart().asSeconds();
        actualizar(juego, dt);
        dibujar(window, juego);
    }
}
int main()
{
    ventana();
}
