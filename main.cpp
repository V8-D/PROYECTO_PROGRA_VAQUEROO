#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <optional>
#include <string>

using namespace std;


const int ANCHO = 800;
const int ALTO = 400;

const float CAMPANA_MIN = 3;
const float CAMPANA_MAX = 8;
const float TIEMPO_DESENFUNDAR = 1;
const float TIEMPO_DISPARAR = 1;
const float TIEMPO_LIMITE = 8;
const float TIEMPO_RESULTADO = 1.5;

const int RONDAS_IA = 5;
const int CANT_RONDAS_MULTI = 3;
const int RONDAS_MULTI[CANT_RONDAS_MULTI] = {3, 5, 9};

const int BOTON_X = 1;
const int BOTON_R2 = 7;
const float ZONA_MUERTA = 20;
const float VELOCIDAD_MIRA = 420;

const float PARTE_CABEZA = 0.22;
const float PARTE_TORSO = 0.40;

const float IA_CURVA = 1.6;
const float IA_REACCION[2] = {0.75, 0.28};
const float IA_FALTA[2] = {0.25, 0.02};
const float IA_PRECISION[2] = {0.40, 0.95};
const float IA_APUNTAR[2] = {0.90, 0.38};
const float IA_FALTA_DESDE = 2;

const int MENU = 0;
const int JUGANDO = 1;
const int FIN = 2;
const int ELEGIR_RONDAS = 3;

const int CONTRA_IA = 0;
const int MULTIJUGADOR = 1;

const int ESPERANDO = 0;
const int CAMPANA = 1;
const int RESULTADO = 2;

const int QUIETO = 0;
const int DESENFUNDADO = 1;
const int DISPARO = 2;


float aleatorio(float a, float b)
{
    return a + (b - a) * rand() / RAND_MAX;
}

float interpolar(float a, float b, float t)
{
    return a + (b - a) * t;
}


class Animacion
{
public:
    sf::Sprite sprite;
    int cuadros;
    int ancho, alto;
    float fps;
    bool repetir;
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

        sprite.setOrigin(sf::Vector2f(ancho / 2.0, alto));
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


sf::FloatRect cajaDibujo(const sf::Image& img, int ancho, int desde, int hasta)
{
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

    if (maxX == -1)
        return sf::FloatRect();

    return sf::FloatRect(sf::Vector2f(minX, minY), sf::Vector2f(maxX - minX + 1, maxY - minY + 1));
}

class Personaje
{
public:
    Animacion espera;
    Animacion desenfunde;
    bool armado;
    bool muerto;
    float tiempoMuerte;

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
        sf::Image img = textura.copyToImage();
        sf::FloatRect cuerpo = cajaDibujo(img, tam, 0, tam);

        int arriba = (int)cuerpo.position.y;
        int altura = (int)cuerpo.size.y;
        int finCabeza = arriba + (int)(altura * PARTE_CABEZA);
        int finTorso = arriba + (int)(altura * (PARTE_CABEZA + PARTE_TORSO));
        int abajo = arriba + altura;

        sf::Transform t = espera.sprite.getTransform();
        cabeza = t.transformRect(cajaDibujo(img, tam, arriba, finCabeza));
        torso = t.transformRect(cajaDibujo(img, tam, finCabeza, finTorso));
        piernas = t.transformRect(cajaDibujo(img, tam, finTorso, abajo));
    }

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

        tiempoMuerte += dt;
        float giro = tiempoMuerte / 0.45;
        float desaparecer = tiempoMuerte;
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
        actual().sprite.setRotation(sf::degrees(0));
        actual().sprite.setColor(sf::Color::White);

        armado = false;
        muerto = false;
        tiempoMuerte = 0;
        espera.reiniciar();
        desenfunde.reiniciar();
    }
};


bool cargarSonido(sf::SoundBuffer& buffer, string nombre)
{
    return buffer.loadFromFile("assets/assets_" + nombre + ".wav");
}

struct Recursos
{
    sf::Texture fondo, vaqueroEspera, esqueletoEspera, vaqueroDraw, esqueletoDraw;
    sf::Font fuente;
    sf::SoundBuffer bufCampana, bufDisparo, bufFalta, bufVictoria;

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


struct Jugador
{
    int estado = QUIETO;
    bool quiereDesenfundar = false;
    bool quiereDisparar = false;
    sf::Vector2f mira;
    float tiempoDesenfunde = 0;
    bool esIA = false;
};

struct Ronda
{
    int estado = ESPERANDO;
    float tiempoParaCampana = 0;
    float tiempoDesdeCampana = 0;
    float tiempoTotal = 0;
    float tiempoResultado = 0;
    int ganador = -1;
    bool falta[2] = {false, false};
};

struct Partida
{
    int modo = CONTRA_IA;
    int rondaActual = 1;
    int totalRondas = RONDAS_IA;
    int victorias[2] = {0, 0};
};

struct CerebroIA
{
    float reaccion = 0;
    float probFalta = 0;
    float precision = 0;
    float tiempoApuntar = 0;

    bool faltaDecidida = false;
    float tiempoFalta = -1;

    bool objetivoElegido = false;
    sf::Vector2f objetivo;
    float velocidad = 0;
    float apuntando = 0;
};

CerebroIA crearIA(int ronda)
{
    float p = pow((ronda - 1) / (float)(RONDAS_IA - 1), IA_CURVA);

    CerebroIA ia;
    ia.reaccion = interpolar(IA_REACCION[0], IA_REACCION[1], p);
    ia.probFalta = interpolar(IA_FALTA[0], IA_FALTA[1], p);
    ia.precision = interpolar(IA_PRECISION[0], IA_PRECISION[1], p);
    ia.tiempoApuntar = interpolar(IA_APUNTAR[0], IA_APUNTAR[1], p);
    return ia;
}

struct Juego
{
    Recursos& recursos;
    sf::Sprite fondo;
    Personaje vaquero;
    Personaje esqueleto;
    Jugador jugadores[2];
    Ronda ronda;
    Partida partida;
    CerebroIA ia;

    sf::Sound sonidoCampana, sonidoFalta, sonidoVictoria;
    sf::Sound disparoVaquero, disparoEsqueleto;

    int pantalla = MENU;
    int opcionMenu = 0;
    int opcionRondas = 0;
    bool stickListo[sf::Joystick::Count];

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
        fondo.setScale(sf::Vector2f((float)ANCHO / rec.fondo.getSize().x, (float)ALTO / rec.fondo.getSize().y));

        sonidoCampana.setVolume(80);
        sonidoFalta.setVolume(80);
        sonidoVictoria.setVolume(80);
        disparoVaquero.setVolume(80);
        disparoEsqueleto.setVolume(80);

        for (int i = 0; i < (int)sf::Joystick::Count; i++)
            stickListo[i] = true;
    }
};

Personaje& personajeDe(Juego& juego, int i)
{
    if (i == 0)
        return juego.vaquero;
    return juego.esqueleto;
}


void nuevaRonda(Juego& juego)
{
    juego.ronda = Ronda();
    juego.ronda.tiempoParaCampana = aleatorio(CAMPANA_MIN, CAMPANA_MAX);

    for (int i = 0; i < 2; i++)
    {
        juego.jugadores[i].estado = QUIETO;
        juego.jugadores[i].quiereDesenfundar = false;
        juego.jugadores[i].quiereDisparar = false;
    }

    juego.jugadores[0].mira = sf::Vector2f(ANCHO / 2 - 18, ALTO / 2);
    juego.jugadores[1].mira = sf::Vector2f(ANCHO / 2 + 18, ALTO / 2);

    juego.vaquero.reiniciar();
    juego.esqueleto.reiniciar();

    if (juego.partida.modo == CONTRA_IA)
        juego.ia = crearIA(juego.partida.rondaActual);
}

void nuevaPartida(Juego& juego, int modo, int rondas)
{
    juego.partida = Partida();
    juego.partida.modo = modo;
    juego.partida.totalRondas = rondas;

    if (modo == CONTRA_IA)
        juego.jugadores[1].esIA = true;
    else
        juego.jugadores[1].esIA = false;
    juego.jugadores[0].esIA = false;

    juego.pantalla = JUGANDO;
    nuevaRonda(juego);
}

void terminarRonda(Juego& juego)
{
    Partida& p = juego.partida;

    if (juego.ronda.ganador != -1)
        p.victorias[juego.ronda.ganador]++;

    int mayoria = p.totalRondas / 2 + 1;
    bool yaGano = p.victorias[0] >= mayoria || p.victorias[1] >= mayoria;

    if (p.rondaActual >= p.totalRondas || (p.modo == MULTIJUGADOR && yaGano))
        juego.pantalla = FIN;
    else
    {
        p.rondaActual++;
        nuevaRonda(juego);
    }
}


void desenfundar(Juego& juego, int i)
{
    Jugador& j = juego.jugadores[i];
    Ronda& r = juego.ronda;

    if (r.estado == RESULTADO || j.estado != QUIETO)
        return;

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

    if (r.estado == RESULTADO || j.estado != DESENFUNDADO)
        return;
    if (r.tiempoDesdeCampana > j.tiempoDesenfunde + TIEMPO_DISPARAR)
        return;

    j.estado = DISPARO;
    personajeDe(juego, i).desenfunde.ultimoCuadro();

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

bool sinOpciones(Juego& juego, int i)
{
    Jugador& j = juego.jugadores[i];
    float t = juego.ronda.tiempoDesdeCampana;

    if (j.estado == DISPARO)
        return true;
    if (j.estado == QUIETO)
        return t > TIEMPO_DESENFUNDAR;
    return t > j.tiempoDesenfunde + TIEMPO_DISPARAR;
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
            r.estado = RESULTADO;
    }
}


void decidirIA(Juego& juego, float dt)
{
    Jugador& yo = juego.jugadores[1];
    CerebroIA& ia = juego.ia;
    Ronda& r = juego.ronda;

    if (!yo.esIA || r.estado == RESULTADO)
        return;

    if (r.estado == ESPERANDO)
    {
        if (!ia.faltaDecidida)
        {
            ia.faltaDecidida = true;

            float hasta = r.tiempoTotal + r.tiempoParaCampana - 0.15;
            if (aleatorio(0, 1) < ia.probFalta && hasta > IA_FALTA_DESDE)
                ia.tiempoFalta = aleatorio(IA_FALTA_DESDE, hasta);
        }

        if (ia.tiempoFalta >= 0 && r.tiempoTotal >= ia.tiempoFalta)
            yo.quiereDesenfundar = true;
    }

    if (r.estado == CAMPANA && yo.estado == QUIETO && r.tiempoDesdeCampana >= ia.reaccion)
        yo.quiereDesenfundar = true;

    if (yo.estado == DESENFUNDADO)
    {
        if (!ia.objetivoElegido)
        {
            ia.objetivoElegido = true;

            sf::FloatRect t = juego.vaquero.torso;
            sf::Vector2f centro(t.position.x + t.size.x / 2, t.position.y + t.size.y / 2);

            if (aleatorio(0, 1) < ia.precision)
                ia.objetivo = centro;
            else
                ia.objetivo = sf::Vector2f(t.position.x - 45, centro.y);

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


sf::Vector2f leerStick(int mando)
{
    float x = sf::Joystick::getAxisPosition(mando, sf::Joystick::Axis::X);
    float y = sf::Joystick::getAxisPosition(mando, sf::Joystick::Axis::Y);

    if (x > -ZONA_MUERTA && x < ZONA_MUERTA) x = 0;
    if (y > -ZONA_MUERTA && y < ZONA_MUERTA) y = 0;

    return sf::Vector2f(x / 100, y / 100);
}

void controles(Juego& juego, const sf::Event& evento)
{
    const sf::Event::JoystickMoved* stick = evento.getIf<sf::Event::JoystickMoved>();
    if (stick != nullptr && stick->axis == sf::Joystick::Axis::Y && stick->joystickId < sf::Joystick::Count)
    {
        bool& listo = juego.stickListo[stick->joystickId];

        if (juego.pantalla == MENU)
        {
            if (stick->position < -50) juego.opcionMenu = 0;
            if (stick->position > 50) juego.opcionMenu = 1;
        }

        if (stick->position > -50 && stick->position < 50)
            listo = true;
        else if (listo)
        {
            listo = false;

            if (juego.pantalla == ELEGIR_RONDAS)
            {
                if (stick->position < 0 && juego.opcionRondas > 0)
                    juego.opcionRondas--;
                if (stick->position > 0 && juego.opcionRondas < CANT_RONDAS_MULTI - 1)
                    juego.opcionRondas++;
            }
        }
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
                nuevaPartida(juego, CONTRA_IA, RONDAS_IA);
            else
                juego.pantalla = ELEGIR_RONDAS;
        }
        break;

    case ELEGIR_RONDAS:
        if (boton->button == BOTON_X)
            nuevaPartida(juego, MULTIJUGADOR, RONDAS_MULTI[juego.opcionRondas]);
        break;

    case FIN:
        if (boton->button == BOTON_X)
            juego.pantalla = MENU;
        break;

    case JUGANDO:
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

void oscurecer(sf::RenderWindow& ventana, int opacidad)
{
    sf::RectangleShape capa(sf::Vector2f(ANCHO, ALTO));
    capa.setFillColor(sf::Color(0, 0, 0, opacidad));
    ventana.draw(capa);
}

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
    opciones[1] = "MULTIJUGADOR LOCAL";

    for (int i = 0; i < 2; i++)
    {
        if (i == juego.opcionMenu)
            escribir(ventana, f, "> " + opciones[i], 24, ANCHO / 2, 190 + i * 60, sf::Color(255, 220, 90));
        else
            escribir(ventana, f, opciones[i], 24, ANCHO / 2, 190 + i * 60, sf::Color(200, 200, 200));
    }

    escribir(ventana, f, "STICK: ELEGIR     X: ACEPTAR", 16, ANCHO / 2, ALTO - 40, sf::Color(220, 220, 220));
}

void pantallaRondas(sf::RenderWindow& ventana, Juego& juego)
{
    sf::Font& f = juego.recursos.fuente;

    oscurecer(ventana, 150);
    escribir(ventana, f, "MULTIJUGADOR", 56, ANCHO / 2, 40, sf::Color(240, 200, 80));

    for (int i = 0; i < CANT_RONDAS_MULTI; i++)
    {
        string texto = "AL MEJOR DE " + to_string(RONDAS_MULTI[i]);

        if (i == juego.opcionRondas)
            escribir(ventana, f, "> " + texto, 24, ANCHO / 2, 160 + i * 50, sf::Color(255, 220, 90));
        else
            escribir(ventana, f, texto, 24, ANCHO / 2, 160 + i * 50, sf::Color(200, 200, 200));
    }

    escribir(ventana, f, "STICK: ELEGIR     X: ACEPTAR", 16, ANCHO / 2, ALTO - 40, sf::Color(220, 220, 220));
}

void pantallaDuelo(sf::RenderWindow& ventana, Juego& juego)
{
    sf::Font& f = juego.recursos.fuente;
    Partida& p = juego.partida;
    Ronda& r = juego.ronda;

    escribir(ventana, f, "ESQUELETO " + to_string(p.victorias[1]), 22, 20, 12, sf::Color::White, 0);
    escribir(ventana, f, "VAQUERO " + to_string(p.victorias[0]), 22, ANCHO - 20, 12, sf::Color::White, 1);
    escribir(ventana, f, "RONDA " + to_string(p.rondaActual) + "/" + to_string(p.totalRondas),
             22, ANCHO / 2, 12, sf::Color(240, 200, 80));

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


void actualizarDuelo(Juego& juego, float dt)
{
    juego.vaquero.actualizar(dt);
    juego.esqueleto.actualizar(dt);

    if (juego.ronda.estado == RESULTADO)
    {
        juego.ronda.tiempoResultado += dt;
        if (juego.ronda.tiempoResultado >= TIEMPO_RESULTADO)
            terminarRonda(juego);
        return;
    }

    for (int i = 0; i < 2; i++)
    {
        Jugador& j = juego.jugadores[i];
        if (j.esIA || j.estado != DESENFUNDADO || !sf::Joystick::isConnected(i))
            continue;

        j.mira += leerStick(i) * VELOCIDAD_MIRA * dt;

        if (j.mira.x < 12) j.mira.x = 12;
        if (j.mira.x > ANCHO - 12) j.mira.x = ANCHO - 12;
        if (j.mira.y < 12) j.mira.y = 12;
        if (j.mira.y > ALTO - 12) j.mira.y = ALTO - 12;
    }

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
    else if (juego.pantalla == ELEGIR_RONDAS)
        pantallaRondas(ventana, juego);
    else if (juego.pantalla == FIN)
        pantallaFin(ventana, juego);
    else
    {
        ventana.draw(juego.vaquero.actual().sprite);
        ventana.draw(juego.esqueleto.actual().sprite);
        dibujarMira(ventana, juego.jugadores[0].mira, sf::Color(255, 50, 40));
        dibujarMira(ventana, juego.jugadores[1].mira, sf::Color(50, 255, 80));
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
