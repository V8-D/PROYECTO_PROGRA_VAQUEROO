#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <optional>
#include <string>

using namespace std;

// ---------- configuracion ----------

const int ANCHO = 800;
const int ALTO = 400;

// tiempos en segundos
const float CAMPANA_MIN = 3;          // la campana suena entre 3 y 8 segundos despues de empezar la ronda
const float CAMPANA_MAX = 8;
const float TIEMPO_DESENFUNDAR = 1;   // plazo para sacar el revolver desde la campana
const float TIEMPO_DISPARAR = 1;      // plazo para disparar desde que sacaste
const float TIEMPO_LIMITE = 8;        // si nadie acierta, la ronda se termina sola
const float TIEMPO_RESULTADO = 1.5;   // cuanto se muestra el resultado de la ronda

const int RONDAS_IA = 5;
const int RONDAS_MULTI = 3;

// mandos de PS4 y PS5
const int BOTON_X = 1;
const int BOTON_R2 = 7;
const float ZONA_MUERTA = 20;         // el stick va de -100 a 100
const float VELOCIDAD_MIRA = 420;     // pixeles por segundo con el stick a fondo

// la hitbox se parte en cabeza, torso y piernas (las piernas son lo que sobra)
const float PARTE_CABEZA = 0.22;
const float PARTE_TORSO = 0.40;

// dificultad de la IA: [0] es para la ronda 1 y [1] para la ultima
const float IA_CURVA = 1.6;                   // mayor a 1: las primeras rondas son faciles y lo dificil llega al final
const float IA_REACCION[2] = {0.75, 0.28};    // cuanto tarda en sacar despues de la campana
const float IA_FALTA[2] = {0.25, 0.02};       // probabilidad de adelantarse a la campana
const float IA_PRECISION[2] = {0.40, 0.95};   // probabilidad de apuntar bien
const float IA_APUNTAR[2] = {0.90, 0.38};     // cuanto tarda en apuntar (tiene que ser menos que TIEMPO_DISPARAR)
const float IA_FALTA_DESDE = 2;               // si se adelanta, nunca antes de estos segundos

// pantallas
const int MENU = 0;
const int JUGANDO = 1;
const int FIN = 2;

// modos de juego
const int CONTRA_IA = 0;
const int MULTIJUGADOR = 1;

// estados de la ronda
const int ESPERANDO = 0;
const int CAMPANA = 1;
const int RESULTADO = 2;

// estados de cada jugador
const int QUIETO = 0;
const int DESENFUNDADO = 1;
const int DISPARO = 2;


// numero al azar entre a y b
float aleatorio(float a, float b)
{
    return a + (b - a) * rand() / RAND_MAX;
}

// valor entre a y b: con t = 0 da a, con t = 1 da b
float interpolar(float a, float b, float t)
{
    return a + (b - a) * t;
}


// ---------- animaciones ----------

// recorre una hoja de sprites que tiene todos los cuadros en una fila
class Animacion
{
public:
    sf::Sprite sprite;
    int cuadros;
    int ancho, alto;
    float fps;
    bool repetir;       // la de espera se repite, la de desenfundar se queda en el ultimo cuadro
    float tiempo;
    bool terminada;

    Animacion(const sf::Texture& textura, int cuadros, int ancho, int alto, float fps, bool repetir) : sprite(textura)
    {
        this->cuadros = cuadros;
        this->ancho = ancho;
        this->alto = alto;
        this->fps = fps;
        this->repetir = repetir;
        tiempo = 0;
        terminada = false;

        sprite.setOrigin(sf::Vector2f(ancho / 2.0, alto));   // el origen son los pies
        mostrarCuadro(0);
    }

    void mostrarCuadro(int c)
    {
        sprite.setTextureRect(sf::IntRect({c * ancho, 0}, {ancho, alto}));
    }

    void actualizar(float dt)
    {
        if (terminada)
            return;

        tiempo += dt;
        int c = (int)(tiempo * fps);

        if (repetir)
            mostrarCuadro(c % cuadros);
        else if (c < cuadros)
            mostrarCuadro(c);
        else
            ultimoCuadro();
    }

    void ultimoCuadro()
    {
        terminada = true;
        mostrarCuadro(cuadros - 1);
    }

    void reiniciar()
    {
        tiempo = 0;
        terminada = false;
        mostrarCuadro(0);
    }
};


// ---------- personajes ----------

// rectangulo donde hay dibujo (pixeles que no son transparentes) entre dos alturas del primer cuadro
sf::FloatRect cajaDibujo(const sf::Image& img, int ancho, int desde, int hasta)
{
    // por si la imagen es mas chica que el cuadro
    if (ancho > (int)img.getSize().x) ancho = img.getSize().x;
    if (hasta > (int)img.getSize().y) hasta = img.getSize().y;

    int minX = ancho, maxX = -1;
    int minY = hasta, maxY = -1;

    for (int y = desde; y < hasta; y++)
    {
        for (int x = 0; x < ancho; x++)
        {
            if (img.getPixel({(unsigned)x, (unsigned)y}).a > 10)
            {
                if (x < minX) minX = x;
                if (x > maxX) maxX = x;
                if (y < minY) minY = y;
                if (y > maxY) maxY = y;
            }
        }
    }

    if (maxX == -1)   // no habia nada dibujado
        return sf::FloatRect();

    return sf::FloatRect(sf::Vector2f(minX, minY), sf::Vector2f(maxX - minX + 1, maxY - minY + 1));
}

// lo que se ve de cada vaquero (las reglas del duelo van en Jugador)
class Personaje
{
public:
    Animacion espera;
    Animacion desenfunde;
    bool armado;
    bool muerto;
    float tiempoMuerte;

    // hitbox en tres partes. como el personaje no se mueve, se calcula una sola vez
    sf::FloatRect cabeza, torso, piernas;

    Personaje(const sf::Texture& texEspera, int cuadros, int tam, float escala,
              const sf::Texture& texDraw, float escalaDraw, float x, float y)
        : espera(texEspera, cuadros, tam, tam, 8, true),
          desenfunde(texDraw, texDraw.getSize().x / 128, 128, 128, 8, false)
    {
        armado = false;
        muerto = false;
        tiempoMuerte = 0;

        espera.sprite.setScale(sf::Vector2f(escala, escala));
        espera.sprite.setPosition(sf::Vector2f(x, y));
        desenfunde.sprite.setScale(sf::Vector2f(escalaDraw, escalaDraw));
        desenfunde.sprite.setPosition(sf::Vector2f(x, y));

        calcularHitbox(texEspera, tam);
    }

    void calcularHitbox(const sf::Texture& textura, int tam)
    {
        // primero se mide el cuerpo entero y despues se parte en tres
        sf::Image img = textura.copyToImage();
        sf::FloatRect cuerpo = cajaDibujo(img, tam, 0, tam);

        int arriba = (int)cuerpo.position.y;
        int altura = (int)cuerpo.size.y;
        int finCabeza = arriba + (int)(altura * PARTE_CABEZA);
        int finTorso = arriba + (int)(altura * (PARTE_CABEZA + PARTE_TORSO));
        int abajo = arriba + altura;

        // getTransform pasa las cajas de la imagen a la ventana (con la escala y la posicion del sprite)
        sf::Transform t = espera.sprite.getTransform();
        cabeza = t.transformRect(cajaDibujo(img, tam, arriba, finCabeza));
        torso = t.transformRect(cajaDibujo(img, tam, finCabeza, finTorso));
        piernas = t.transformRect(cajaDibujo(img, tam, finTorso, abajo));
    }

    // la animacion que se esta viendo
    Animacion& actual()
    {
        if (armado)
            return desenfunde;
        return espera;
    }

    void actualizar(float dt)
    {
        if (!muerto)
        {
            actual().actualizar(dt);
            return;
        }

        // se cae de costado y se va desapareciendo
        tiempoMuerte += dt;
        float giro = tiempoMuerte / 0.45;    // tarda 0.45 s en caer
        float desaparecer = tiempoMuerte;    // y 1 s en desaparecer
        if (giro > 1) giro = 1;
        if (desaparecer > 1) desaparecer = 1;

        actual().sprite.setRotation(sf::degrees(90 * giro));
        actual().sprite.setColor(sf::Color(255, 255, 255, (int)(255 * (1 - desaparecer))));
    }

    bool leDio(sf::Vector2f punto)
    {
        return cabeza.contains(punto) || torso.contains(punto) || piernas.contains(punto);
    }

    void reiniciar()
    {
        // solo la animacion que se estaba viendo pudo quedar tirada en el piso
        actual().sprite.setRotation(sf::degrees(0));
        actual().sprite.setColor(sf::Color::White);

        armado = false;
        muerto = false;
        tiempoMuerte = 0;
        espera.reiniciar();
        desenfunde.reiniciar();
    }
};


// ---------- imagenes, fuente y sonidos ----------

// los sonidos no son obligatorios: si falta uno, SFML avisa en la consola y el juego sigue sin ese sonido
bool cargarSonido(sf::SoundBuffer& buffer, string nombre)
{
    return buffer.loadFromFile("assets/" + nombre + ".wav");
}

struct Recursos
{
    sf::Texture fondo, vaqueroEspera, esqueletoEspera, vaqueroDraw, esqueletoDraw;
    sf::Font fuente;
    sf::SoundBuffer bufCampana, bufDisparo, bufFalta, bufVictoria;

    // las imagenes y la fuente si son obligatorias (si falta una, SFML dice cual en la consola)
    bool cargar()
    {
        if (!fondo.loadFromFile("assets/fondo.jpeg")) return false;
        if (!vaqueroEspera.loadFromFile("assets/vaquero_espera.png")) return false;
        if (!esqueletoEspera.loadFromFile("assets/esqueleto_espera.png")) return false;
        if (!vaqueroDraw.loadFromFile("assets/vaquero_draw.png")) return false;
        if (!esqueletoDraw.loadFromFile("assets/esqueleto_draw.png")) return false;
        if (!fuente.openFromFile("assets/mensajes_letras.ttf")) return false;

        cargarSonido(bufCampana, "campana");
        cargarSonido(bufDisparo, "disparo");
        cargarSonido(bufFalta, "falta");
        cargarSonido(bufVictoria, "victoria");
        return true;
    }
};


// ---------- datos del duelo ----------

struct Jugador
{
    int estado = QUIETO;
    bool quiereDesenfundar = false;   // lo marca el mando o la IA y dura un solo cuadro
    bool quiereDisparar = false;
    sf::Vector2f mira;
    float tiempoDesenfunde = 0;       // segundos desde la campana hasta que saco
    bool esIA = false;
};

struct Ronda
{
    int estado = ESPERANDO;
    float tiempoParaCampana = 0;      // cuenta regresiva
    float tiempoDesdeCampana = 0;
    float tiempoTotal = 0;            // desde que empezo la ronda
    float tiempoResultado = 0;        // cuanto lleva mostrandose el resultado
    int ganador = -1;                 // -1 nadie, 0 vaquero, 1 esqueleto
    bool falta[2] = {false, false};
};

struct Partida
{
    int modo = CONTRA_IA;
    int rondaActual = 1;
    int totalRondas = RONDAS_IA;
    int victorias[2] = {0, 0};
};

// lo que la IA tiene decidido para la ronda
struct CerebroIA
{
    float reaccion = 0;
    float probFalta = 0;
    float precision = 0;
    float tiempoApuntar = 0;

    bool faltaDecidida = false;
    float tiempoFalta = -1;           // en que segundo se adelanta (-1 = esta ronda no lo hace)

    bool objetivoElegido = false;
    sf::Vector2f objetivo;            // a donde lleva la mira
    float velocidad = 0;              // para llegar justo cuando le toca disparar
    float apuntando = 0;              // cuanto lleva apuntando
};

// cada ronda la IA reacciona mas rapido, se adelanta menos y apunta mejor
CerebroIA crearIA(int ronda)
{
    // p va de 0 en la primera ronda a 1 en la ultima, pasando por la curva
    float p = pow((ronda - 1) / (float)(RONDAS_IA - 1), IA_CURVA);

    CerebroIA ia;
    ia.reaccion = interpolar(IA_REACCION[0], IA_REACCION[1], p);
    ia.probFalta = interpolar(IA_FALTA[0], IA_FALTA[1], p);
    ia.precision = interpolar(IA_PRECISION[0], IA_PRECISION[1], p);
    ia.tiempoApuntar = interpolar(IA_APUNTAR[0], IA_APUNTAR[1], p);
    return ia;
}

// todo lo del juego junto
struct Juego
{
    Recursos& recursos;
    sf::Sprite fondo;
    Personaje vaquero;       // jugador 0, a la derecha
    Personaje esqueleto;     // jugador 1, a la izquierda
    Jugador jugadores[2];
    Ronda ronda;
    Partida partida;
    CerebroIA ia;

    sf::Sound sonidoCampana, sonidoFalta, sonidoVictoria;
    sf::Sound disparoVaquero, disparoEsqueleto;   // uno para cada uno, asi si disparan casi juntos se escuchan los dos

    int pantalla = MENU;
    int opcionMenu = 0;      // 0 contra la IA, 1 multijugador

    Juego(Recursos& rec)
        : recursos(rec),
          fondo(rec.fondo),
          vaquero(rec.vaqueroEspera, 5, 128, 2, rec.vaqueroDraw, 2, 580, 360),
          esqueleto(rec.esqueletoEspera, 4, 768, 1.0 / 3, rec.esqueletoDraw, 2, 220, 360),
          sonidoCampana(rec.bufCampana),
          sonidoFalta(rec.bufFalta),
          sonidoVictoria(rec.bufVictoria),
          disparoVaquero(rec.bufDisparo),
          disparoEsqueleto(rec.bufDisparo)
    {
        // el fondo se estira para llenar la ventana
        fondo.setScale(sf::Vector2f((float)ANCHO / rec.fondo.getSize().x, (float)ALTO / rec.fondo.getSize().y));

        sonidoCampana.setVolume(80);
        sonidoFalta.setVolume(80);
        sonidoVictoria.setVolume(80);
        disparoVaquero.setVolume(80);
        disparoEsqueleto.setVolume(80);
    }
};

// el personaje de cada jugador
Personaje& personajeDe(Juego& juego, int i)
{
    if (i == 0)
        return juego.vaquero;
    return juego.esqueleto;
}


// ---------- rondas y partida ----------

void nuevaRonda(Juego& juego)
{
    juego.ronda = Ronda();
    juego.ronda.tiempoParaCampana = aleatorio(CAMPANA_MIN, CAMPANA_MAX);

    for (int i = 0; i < 2; i++)
    {
        juego.jugadores[i].estado = QUIETO;
        juego.jugadores[i].quiereDesenfundar = false;   // por si apretaron algo mientras salia el resultado
        juego.jugadores[i].quiereDisparar = false;
    }

    // las miras empiezan en el centro, un poco separadas
    juego.jugadores[0].mira = sf::Vector2f(ANCHO / 2 - 18, ALTO / 2);
    juego.jugadores[1].mira = sf::Vector2f(ANCHO / 2 + 18, ALTO / 2);

    juego.vaquero.reiniciar();
    juego.esqueleto.reiniciar();

    if (juego.partida.modo == CONTRA_IA)
        juego.ia = crearIA(juego.partida.rondaActual);
}

void nuevaPartida(Juego& juego, int modo)
{
    juego.partida = Partida();
    juego.partida.modo = modo;

    if (modo == CONTRA_IA)
    {
        juego.partida.totalRondas = RONDAS_IA;
        juego.jugadores[1].esIA = true;
    }
    else
    {
        juego.partida.totalRondas = RONDAS_MULTI;
        juego.jugadores[1].esIA = false;
    }
    juego.jugadores[0].esIA = false;

    juego.pantalla = JUGANDO;
    nuevaRonda(juego);
}

void terminarRonda(Juego& juego)
{
    Partida& p = juego.partida;

    if (juego.ronda.ganador != -1)
        p.victorias[juego.ronda.ganador]++;

    // en multijugador se termina antes si alguien ya gano 2 de 3
    int mayoria = RONDAS_MULTI / 2 + 1;
    bool yaGano = p.victorias[0] >= mayoria || p.victorias[1] >= mayoria;

    if (p.rondaActual >= p.totalRondas || (p.modo == MULTIJUGADOR && yaGano))
        juego.pantalla = FIN;
    else
    {
        p.rondaActual++;
        nuevaRonda(juego);
    }
}


// ---------- reglas del duelo ----------

void desenfundar(Juego& juego, int i)
{
    Jugador& j = juego.jugadores[i];
    Ronda& r = juego.ronda;

    if (r.estado == RESULTADO || j.estado != QUIETO)
        return;

    // sacar antes de la campana es falta y pierdes la ronda
    if (r.estado == ESPERANDO)
    {
        r.falta[i] = true;
        r.ganador = 1 - i;
        r.estado = RESULTADO;
        personajeDe(juego, i).muerto = true;
        juego.sonidoFalta.play();
        juego.sonidoVictoria.play();
        return;
    }

    // si ya paso el plazo, en esta ronda ya no puede sacar
    if (r.tiempoDesdeCampana > TIEMPO_DESENFUNDAR)
        return;

    j.estado = DESENFUNDADO;
    j.tiempoDesenfunde = r.tiempoDesdeCampana;
    personajeDe(juego, i).armado = true;
}

void disparar(Juego& juego, int i)
{
    Jugador& j = juego.jugadores[i];
    Ronda& r = juego.ronda;

    // hay que tener el revolver afuera, hay una sola bala y un plazo para usarla
    if (r.estado == RESULTADO || j.estado != DESENFUNDADO)
        return;
    if (r.tiempoDesdeCampana > j.tiempoDesenfunde + TIEMPO_DISPARAR)
        return;

    j.estado = DISPARO;
    personajeDe(juego, i).desenfunde.ultimoCuadro();   // el revolver queda afuera del todo

    if (i == 0)
        juego.disparoVaquero.play();
    else
        juego.disparoEsqueleto.play();

    Personaje& rival = personajeDe(juego, 1 - i);
    if (rival.leDio(j.mira))
    {
        r.ganador = i;
        r.estado = RESULTADO;
        rival.muerto = true;
        juego.sonidoVictoria.play();
    }
}

// true si el jugador ya no puede hacer nada mas en esta ronda
bool sinOpciones(Juego& juego, int i)
{
    Jugador& j = juego.jugadores[i];
    float t = juego.ronda.tiempoDesdeCampana;

    if (j.estado == DISPARO)
        return true;                                   // ya gasto su bala
    if (j.estado == QUIETO)
        return t > TIEMPO_DESENFUNDAR;                 // no saco a tiempo
    return t > j.tiempoDesenfunde + TIEMPO_DISPARAR;   // saco pero no disparo a tiempo
}

void actualizarReloj(Juego& juego, float dt)
{
    Ronda& r = juego.ronda;

    if (r.estado == ESPERANDO)
    {
        r.tiempoTotal += dt;
        r.tiempoParaCampana -= dt;

        if (r.tiempoParaCampana <= 0)
        {
            r.estado = CAMPANA;
            juego.sonidoCampana.play();
        }
    }
    else if (r.estado == CAMPANA)
    {
        r.tiempoTotal += dt;
        r.tiempoDesdeCampana += dt;

        if (r.tiempoDesdeCampana >= TIEMPO_LIMITE)
            r.estado = RESULTADO;   // nadie acerto a tiempo
    }
}


// ---------- IA ----------

// la IA juega con el esqueleto (jugador 1) y pide las mismas cosas que pediria un mando
void decidirIA(Juego& juego, float dt)
{
    Jugador& yo = juego.jugadores[1];
    CerebroIA& ia = juego.ia;
    Ronda& r = juego.ronda;

    if (!yo.esIA || r.estado == RESULTADO)
        return;

    // antes de la campana: a veces se adelanta y comete falta
    if (r.estado == ESPERANDO)
    {
        // se decide una sola vez por ronda si se va a adelantar y en que segundo
        if (!ia.faltaDecidida)
        {
            ia.faltaDecidida = true;

            // entre los 2 segundos y un poquito antes de la campana
            float hasta = r.tiempoTotal + r.tiempoParaCampana - 0.15;
            if (aleatorio(0, 1) < ia.probFalta && hasta > IA_FALTA_DESDE)
                ia.tiempoFalta = aleatorio(IA_FALTA_DESDE, hasta);
        }

        if (ia.tiempoFalta >= 0 && r.tiempoTotal >= ia.tiempoFalta)
            yo.quiereDesenfundar = true;
    }

    // despues de la campana saca cuando le toca segun su reaccion
    if (r.estado == CAMPANA && yo.estado == QUIETO && r.tiempoDesdeCampana >= ia.reaccion)
        yo.quiereDesenfundar = true;

    // con el revolver afuera lleva la mira hasta su objetivo y dispara
    if (yo.estado == DESENFUNDADO)
    {
        // el objetivo se elige una sola vez
        if (!ia.objetivoElegido)
        {
            ia.objetivoElegido = true;

            // segun su precision apunta al centro del torso (acierta) o un poco al costado (falla)
            sf::FloatRect t = juego.vaquero.torso;
            sf::Vector2f centro(t.position.x + t.size.x / 2, t.position.y + t.size.y / 2);

            if (aleatorio(0, 1) < ia.precision)
                ia.objetivo = centro;
            else
                ia.objetivo = sf::Vector2f(t.position.x - 45, centro.y);

            // velocidad justa para llegar cuando le toque disparar
            sf::Vector2f camino = ia.objetivo - yo.mira;
            ia.velocidad = sqrt(camino.x * camino.x + camino.y * camino.y) / ia.tiempoApuntar;
        }

        sf::Vector2f d = ia.objetivo - yo.mira;
        float distancia = sqrt(d.x * d.x + d.y * d.y);
        float paso = ia.velocidad * dt;

        if (distancia <= paso)
            yo.mira = ia.objetivo;
        else
            yo.mira += d / distancia * paso;

        ia.apuntando += dt;
        if (ia.apuntando >= ia.tiempoApuntar)
            yo.quiereDisparar = true;
    }
}


// ---------- mandos ----------

// stick izquierdo, devuelve de -1 a 1 en cada eje
sf::Vector2f leerStick(int mando)
{
    float x = sf::Joystick::getAxisPosition(mando, sf::Joystick::Axis::X);
    float y = sf::Joystick::getAxisPosition(mando, sf::Joystick::Axis::Y);

    // un stick suelto nunca marca justo 0, asi que lo que esta cerca del centro no cuenta
    if (x > -ZONA_MUERTA && x < ZONA_MUERTA) x = 0;
    if (y > -ZONA_MUERTA && y < ZONA_MUERTA) y = 0;

    return sf::Vector2f(x / 100, y / 100);
}

void controles(Juego& juego, const sf::Event& evento)
{
    // en el menu el stick elige: arriba contra la IA, abajo multijugador
    const sf::Event::JoystickMoved* stick = evento.getIf<sf::Event::JoystickMoved>();
    if (juego.pantalla == MENU && stick != nullptr && stick->axis == sf::Joystick::Axis::Y)
    {
        if (stick->position < -50) juego.opcionMenu = 0;
        if (stick->position > 50) juego.opcionMenu = 1;
    }

    const sf::Event::JoystickButtonPressed* boton = evento.getIf<sf::Event::JoystickButtonPressed>();
    if (boton == nullptr)
        return;

    switch (juego.pantalla)
    {
    case MENU:
        if (boton->button == BOTON_X)
        {
            if (juego.opcionMenu == 0)
                nuevaPartida(juego, CONTRA_IA);
            else
                nuevaPartida(juego, MULTIJUGADOR);
        }
        break;

    case FIN:
        if (boton->button == BOTON_X)
            juego.pantalla = MENU;
        break;

    case JUGANDO:
        // el mando 0 es el vaquero y el mando 1 el esqueleto
        if (boton->joystickId < 2 && !juego.jugadores[boton->joystickId].esIA)
        {
            if (boton->button == BOTON_X)
                juego.jugadores[boton->joystickId].quiereDesenfundar = true;
            if (boton->button == BOTON_R2)
                juego.jugadores[boton->joystickId].quiereDisparar = true;
        }
        break;
    }
}


// ---------- dibujo ----------

// texto con borde negro. alineado: 0 a la izquierda, 0.5 centrado, 1 a la derecha
void escribir(sf::RenderWindow& ventana, sf::Font& fuente, string texto, int tam,
              float x, float y, sf::Color color, float alineado = 0.5)
{
    sf::Text t(fuente, texto, tam);
    t.setFillColor(color);
    t.setOutlineColor(sf::Color::Black);
    t.setOutlineThickness(3);

    sf::FloatRect caja = t.getLocalBounds();
    t.setOrigin(sf::Vector2f(caja.position.x + caja.size.x * alineado, caja.position.y));
    t.setPosition(sf::Vector2f(x, y));
    ventana.draw(t);
}

// capa negra transparente para que se lean las letras sobre el fondo
void oscurecer(sf::RenderWindow& ventana, int opacidad)
{
    sf::RectangleShape capa(sf::Vector2f(ANCHO, ALTO));
    capa.setFillColor(sf::Color(0, 0, 0, opacidad));
    ventana.draw(capa);
}

// la mira: dos rayitas en cruz y un circulito en el medio
void dibujarMira(sf::RenderWindow& ventana, sf::Vector2f pos, sf::Color color)
{
    sf::RectangleShape horizontal(sf::Vector2f(24, 2));
    horizontal.setOrigin(sf::Vector2f(12, 1));
    horizontal.setPosition(pos);
    horizontal.setFillColor(color);

    sf::RectangleShape vertical(sf::Vector2f(2, 24));
    vertical.setOrigin(sf::Vector2f(1, 12));
    vertical.setPosition(pos);
    vertical.setFillColor(color);

    sf::CircleShape centro(3);
    centro.setOrigin(sf::Vector2f(3, 3));
    centro.setPosition(pos);
    centro.setFillColor(sf::Color::Transparent);
    centro.setOutlineColor(color);
    centro.setOutlineThickness(1.5);

    ventana.draw(horizontal);
    ventana.draw(vertical);
    ventana.draw(centro);
}

void pantallaMenu(sf::RenderWindow& ventana, Juego& juego)
{
    sf::Font& f = juego.recursos.fuente;

    oscurecer(ventana, 150);
    escribir(ventana, f, "DUELO", 72, ANCHO / 2, 40, sf::Color(240, 200, 80));

    string opciones[2];
    opciones[0] = "CONTRA LA IA (" + to_string(RONDAS_IA) + " RONDAS)";
    opciones[1] = "MULTIJUGADOR LOCAL (AL MEJOR DE " + to_string(RONDAS_MULTI) + ")";

    for (int i = 0; i < 2; i++)
    {
        // la opcion elegida va con flechita y en amarillo
        if (i == juego.opcionMenu)
            escribir(ventana, f, "> " + opciones[i], 24, ANCHO / 2, 190 + i * 60, sf::Color(255, 220, 90));
        else
            escribir(ventana, f, opciones[i], 24, ANCHO / 2, 190 + i * 60, sf::Color(200, 200, 200));
    }

    escribir(ventana, f, "STICK: ELEGIR     X: ACEPTAR", 16, ANCHO / 2, ALTO - 40, sf::Color(220, 220, 220));
}

void pantallaDuelo(sf::RenderWindow& ventana, Juego& juego)
{
    sf::Font& f = juego.recursos.fuente;
    Partida& p = juego.partida;
    Ronda& r = juego.ronda;

    // marcador: el esqueleto a la izquierda y el vaquero a la derecha, como estan parados
    escribir(ventana, f, "ESQUELETO " + to_string(p.victorias[1]), 22, 20, 12, sf::Color::White, 0);
    escribir(ventana, f, "VAQUERO " + to_string(p.victorias[0]), 22, ANCHO - 20, 12, sf::Color::White, 1);
    escribir(ventana, f, "RONDA " + to_string(p.rondaActual) + "/" + to_string(p.totalRondas),
             22, ANCHO / 2, 12, sf::Color(240, 200, 80));

    // mensaje del medio
    if (r.estado == ESPERANDO)
        escribir(ventana, f, "PREPARADOS...", 48, ANCHO / 2, 90, sf::Color(230, 230, 230));
    else if (r.estado == CAMPANA)
        escribir(ventana, f, "FUEGO!", 72, ANCHO / 2, 90, sf::Color(255, 70, 40));
    else
    {
        string mensaje = "NADIE ACERTO";
        if (r.falta[0]) mensaje = "FALTA DEL VAQUERO";
        else if (r.falta[1]) mensaje = "FALTA DEL ESQUELETO";
        else if (r.ganador == 0) mensaje = "GANA EL VAQUERO";
        else if (r.ganador == 1) mensaje = "GANA EL ESQUELETO";

        escribir(ventana, f, mensaje, 48, ANCHO / 2, 90, sf::Color(255, 220, 90));
    }
}

void pantallaFin(sf::RenderWindow& ventana, Juego& juego)
{
    sf::Font& f = juego.recursos.fuente;
    Partida& p = juego.partida;

    oscurecer(ventana, 170);
    escribir(ventana, f, "FIN DE LA PARTIDA", 40, ANCHO / 2, 50, sf::Color(240, 200, 80));

    string ganador = "EMPATE";
    if (p.victorias[0] > p.victorias[1]) ganador = "GANA EL VAQUERO";
    if (p.victorias[1] > p.victorias[0]) ganador = "GANA EL ESQUELETO";
    escribir(ventana, f, ganador, 56, ANCHO / 2, 130, sf::Color(255, 220, 90));

    escribir(ventana, f, "ESQUELETO " + to_string(p.victorias[1]) + "  -  " + to_string(p.victorias[0]) + " VAQUERO",
             28, ANCHO / 2, 240, sf::Color::White);
    escribir(ventana, f, "X: VOLVER AL MENU", 16, ANCHO / 2, ALTO - 40, sf::Color(220, 220, 220));
}


// ---------- cada cuadro ----------

void actualizarDuelo(Juego& juego, float dt)
{
    juego.vaquero.actualizar(dt);
    juego.esqueleto.actualizar(dt);

    // con la ronda terminada se muestra el resultado un rato y se pasa a la siguiente
    if (juego.ronda.estado == RESULTADO)
    {
        juego.ronda.tiempoResultado += dt;
        if (juego.ronda.tiempoResultado >= TIEMPO_RESULTADO)
            terminarRonda(juego);
        return;
    }

    // 1. cada jugador mueve su mira con el stick, pero solo con el revolver afuera
    for (int i = 0; i < 2; i++)
    {
        Jugador& j = juego.jugadores[i];
        if (j.esIA || j.estado != DESENFUNDADO || !sf::Joystick::isConnected(i))
            continue;

        j.mira += leerStick(i) * VELOCIDAD_MIRA * dt;

        // que no se salga de la pantalla
        if (j.mira.x < 12) j.mira.x = 12;
        if (j.mira.x > ANCHO - 12) j.mira.x = ANCHO - 12;
        if (j.mira.y < 12) j.mira.y = 12;
        if (j.mira.y > ALTO - 12) j.mira.y = ALTO - 12;
    }

    // 2. la IA decide y despues se hace lo que pidio cada uno
    decidirIA(juego, dt);

    for (int i = 0; i < 2; i++)
    {
        if (juego.jugadores[i].quiereDesenfundar)
            desenfundar(juego, i);
        if (juego.jugadores[i].quiereDisparar)
            disparar(juego, i);

        juego.jugadores[i].quiereDesenfundar = false;
        juego.jugadores[i].quiereDisparar = false;
    }

    // 3. si ninguno de los dos puede hacer nada mas, la ronda termina sin puntos
    if (juego.ronda.estado == CAMPANA && sinOpciones(juego, 0) && sinOpciones(juego, 1))
        juego.ronda.estado = RESULTADO;

    actualizarReloj(juego, dt);
}

void dibujar(sf::RenderWindow& ventana, Juego& juego)
{
    ventana.clear();
    ventana.draw(juego.fondo);

    if (juego.pantalla == MENU)
        pantallaMenu(ventana, juego);
    else if (juego.pantalla == FIN)
        pantallaFin(ventana, juego);
    else
    {
        ventana.draw(juego.vaquero.actual().sprite);
        ventana.draw(juego.esqueleto.actual().sprite);
        dibujarMira(ventana, juego.jugadores[0].mira, sf::Color(255, 50, 40));   // roja
        dibujarMira(ventana, juego.jugadores[1].mira, sf::Color(50, 255, 80));   // verde
        pantallaDuelo(ventana, juego);
    }

    ventana.display();
}


int main()
{
    srand(time(0));

    sf::RenderWindow ventana(sf::VideoMode({ANCHO, ALTO}), "Duelo");
    ventana.setFramerateLimit(60);

    Recursos recursos;
    if (!recursos.cargar())
        return 1;

    Juego juego(recursos);

    // la musica tambien es opcional
    sf::Music musica;
    if (musica.openFromFile("assets/musica.ogg"))
    {
        musica.setLooping(true);
        musica.setVolume(35);
        musica.play();
    }

    sf::Clock reloj;

    while (ventana.isOpen())
    {
        while (const optional evento = ventana.pollEvent())
        {
            if (evento->is<sf::Event::Closed>())
                ventana.close();
            controles(juego, *evento);
        }

        float dt = reloj.restart().asSeconds();
        if (juego.pantalla == JUGANDO)
            actualizarDuelo(juego, dt);

        dibujar(ventana, juego);
    }

    return 0;
}
