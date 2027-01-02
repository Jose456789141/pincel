#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/ui/ColorPickPopup.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <random>
#include <vector>

using namespace geode::prelude;

enum Accion {
    DIBUJAR, BORRAR, BALDE, DESHACER, TIPO, PREDIC, OBJS,
    LIBRE, LINEA, RECT, CIRCULO, OVALO, TRIANGULO, RELLENO,
    COLOR, COPIAR, FONDO,
    ROT, TAM, MATIZ, SATUR, BRILLO,
    CAPA_MENOS, CAPA_MAS, OPAC_MENOS, OPAC_MAS, SUBIR, BAJAR,
    ANIMAR, CUADRO_MENOS, CUADRO_MAS, DUPLICAR, PLAY, FPS, CEBOLLA,
    OPTIM, TOL, SOLAPE,
    GIRAR_MENU, GIRAR_LIENZO, ENDEREZAR, SONIDO, TEMA, ESCALA, TRANSP,
    ABRIR, PESTANA = 100
};

struct Boton {
    CCMenuItemSpriteExtra* item;
    CCDrawNode* caja;
    CCLabelBMFont* label;
    int pestana;
    int accion;
};

// Rectangulo que se rellena con un solo objeto estirado
struct Franja { float x0, x1, y0, y1; };

static void agregarFranja(std::vector<Franja>& lista, Franja n) {
    for (auto& f : lista) {
        if (std::abs(f.y1 - n.y0) < 0.1f && std::abs(f.x0 - n.x0) < 1.f && std::abs(f.x1 - n.x1) < 1.f) {
            f.y1 = n.y1;
            return;
        }
    }
    lista.push_back(n);
}

class $modify(MiEditor, EditorUI) {
    struct Fields {
        bool listo = false, dibujar = false, borrar = false, balde = false, copiando = false;
        bool gesto = false, horizontal = false, abierto = false, girarLienzo = true;
        bool animar = false, play = false, cebolla = true, fondoElegido = false;
        bool optimizar = false, relleno = false;
        int pestana = 0, capa = 0, barraActiva = 0, forma = 0, tipo = 0;
        int predic = 50, objetos = 0, cuadros = 1, fps = 8;
        int varRot = 0, varTam = 0, matiz = 0, satur = 0, brillo = 0;
        int tema = 0, sonido = 1;
        short capaEditor = -1;
        float tam = 0.2f, opPincel = 1.f, tiempo = 0.f;
        float tol = 2.f, solape = 1.f, escala = 1.f, transp = 0.9f;
        std::array<float, 99> opacidad{};
        CCTouch* dedo1 = nullptr;
        CCTouch* dedo2 = nullptr;
        CCTouch* dedoBarra = nullptr;
        CCTouch* dedoCopia = nullptr;
        CCPoint inicio;
        std::vector<CCPoint> trazo;
        std::vector<Ref<CCNode>> ocultos;
        std::vector<CCPoint> posiciones;
        std::vector<bool> visibles;
        std::vector<std::vector<Ref<GameObject>>> historial;
        std::vector<Boton> botones;
        CCMenu* menu = nullptr;
        CCDrawNode* panel = nullptr;
        CCDrawNode* barras = nullptr;
        CCDrawNode* vista = nullptr;
        CCLabelBMFont* estado = nullptr;
        CCLabelBMFont* textoBarras = nullptr;
        ccColor3B color = {255, 255, 255};
        ccColor3B fondo = {40, 125, 255};
        std::mt19937 azar{std::random_device{}()};
    };

    // ================= Interfaz =================
    bool init(LevelEditorLayer* nivel) {
        if (!EditorUI::init(nivel)) return false;
        auto f = m_fields.self();
        for (int i = 0; i < 99; i++) {
            f->opacidad[i] = Mod::get()->getSavedValue<float>(clave(fmt::format("op{}", i)), 1.f);
        }
        f->cuadros = Mod::get()->getSavedValue<int>(clave("cuadros"), 1);
        f->tema = Mod::get()->getSavedValue<int>("tema", 0);
        f->sonido = Mod::get()->getSavedValue<int>("sonido", 1);
        f->escala = Mod::get()->getSavedValue<float>("escala", 1.f);
        f->transp = Mod::get()->getSavedValue<float>("transp", 0.9f);
        f->horizontal = Mod::get()->getSavedValue<bool>("horizontal", false);

        f->panel = CCDrawNode::create();
        this->addChild(f->panel, 199);
        f->menu = CCMenu::create();
        f->menu->setPosition({0, 0});
        this->addChild(f->menu, 200);

        crear(-1, ABRIR);
        const char* nombres[] = {"Pincel", "Formas", "Color", "Textura", "Capas", "Anim", "Optim", "Vista"};
        for (int i = 0; i < 8; i++) crear(-2, PESTANA + i, nombres[i]);
        for (int a : {DIBUJAR, BORRAR, BALDE, DESHACER, TIPO, PREDIC, OBJS}) crear(0, a);
        for (int a : {LIBRE, LINEA, RECT, CIRCULO, OVALO, TRIANGULO, RELLENO}) crear(1, a);
        for (int a : {COLOR, COPIAR, FONDO}) crear(2, a);
        for (int a : {ROT, TAM, MATIZ, SATUR, BRILLO}) crear(3, a);
        for (int a : {CAPA_MENOS, CAPA_MAS, OPAC_MENOS, OPAC_MAS, SUBIR, BAJAR}) crear(4, a);
        for (int a : {ANIMAR, CUADRO_MENOS, CUADRO_MAS, DUPLICAR, PLAY, FPS, CEBOLLA}) crear(5, a);
        for (int a : {OPTIM, TOL, SOLAPE}) crear(6, a);
        for (int a : {GIRAR_MENU, GIRAR_LIENZO, ENDEREZAR, SONIDO, TEMA, ESCALA, TRANSP}) crear(7, a);

        f->estado = CCLabelBMFont::create("", "bigFont.fnt");
        f->estado->setScale(0.35f);
        this->addChild(f->estado, 200);
        f->barras = CCDrawNode::create();
        this->addChild(f->barras, 200);
        f->textoBarras = CCLabelBMFont::create("Tam  Opac", "bigFont.fnt");
        f->textoBarras->setScale(0.3f);
        this->addChild(f->textoBarras, 200);

        f->listo = true;
        actualizar();
        this->schedule(schedule_selector(MiEditor::cadaCuadro));
        return true;
    }

    void crear(int pestana, int accion, const char* texto = "-") {
        auto nodo = CCNode::create();
        nodo->setContentSize({68.f, 24.f});
        auto caja = CCDrawNode::create();
        nodo->addChild(caja);
        auto label = CCLabelBMFont::create(texto, "bigFont.fnt");
        label->setPosition({34.f, 13.f});
        nodo->addChild(label, 1);
        auto item = CCMenuItemSpriteExtra::create(nodo, this, menu_selector(MiEditor::alBoton));
        item->setTag(accion);
        m_fields->menu->addChild(item);
        m_fields->botones.push_back({item, caja, label, pestana, accion});
    }

    ccColor3B acento() {
        static const ccColor3B temas[] = {{255, 205, 20}, {40, 220, 255}, {255, 90, 180}, {110, 240, 90}};
        return temas[m_fields->tema % 4];
    }

    void rect(CCDrawNode* d, CCPoint a, CCPoint b, ccColor4F relleno, ccColor4F borde) {
        CCPoint v[4] = {a, {b.x, a.y}, b, {a.x, b.y}};
        d->drawPolygon(v, 4, relleno, 1.f, borde);
    }

    std::string siNo(const char* nombre, bool v) {
        return fmt::format("{} {}", nombre, v ? "SI" : "NO");
    }

    std::string texto(int a) {
        auto f = m_fields.self();
        static const char* tipos[] = {"Normal", "Difuso", "Glow"};
        static const char* sonidos[] = {"Mudo", "Click", "Cofre"};
        static const char* temas[] = {"Amarillo", "Cian", "Rosa", "Verde"};
        switch (a) {
            case ABRIR: return f->abierto ? "Cerrar" : "Menu";
            case DIBUJAR: return "Dibujar";
            case BORRAR: return "Borrar";
            case BALDE: return "Balde";
            case DESHACER: return "Deshacer";
            case TIPO: return tipos[f->tipo];
            case PREDIC: return fmt::format("Predic {}", f->predic);
            case OBJS: return f->objetos ? fmt::format("Objs {}", f->objetos) : std::string("Objs auto");
            case LIBRE: return "Libre";
            case LINEA: return "Linea";
            case RECT: return "Rect";
            case CIRCULO: return "Circulo";
            case OVALO: return "Ovalo";
            case TRIANGULO: return "Triang";
            case RELLENO: return siNo("Relleno", f->relleno);
            case COLOR: return "Elegir";
            case COPIAR: return "Copiar";
            case FONDO: return "Fondo";
            case ROT: return fmt::format("Rot {}", f->varRot);
            case TAM: return fmt::format("Tam {}", f->varTam);
            case MATIZ: return fmt::format("Matiz {}", f->matiz);
            case SATUR: return fmt::format("Satur {}", f->satur);
            case BRILLO: return fmt::format("Brillo {}", f->brillo);
            case CAPA_MENOS: return "Capa -";
            case CAPA_MAS: return "Capa +";
            case OPAC_MENOS: return "Opac -";
            case OPAC_MAS: return "Opac +";
            case SUBIR: return "Subir";
            case BAJAR: return "Bajar";
            case ANIMAR: return siNo("Animar", f->animar);
            case CUADRO_MENOS: return "Cuadro -";
            case CUADRO_MAS: return "Cuadro +";
            case DUPLICAR: return "Duplicar";
            case PLAY: return f->play ? "Parar" : "Play";
            case FPS: return fmt::format("FPS {}", f->fps);
            case CEBOLLA: return siNo("Cebolla", f->cebolla);
            case OPTIM: return siNo("Optim", f->optimizar);
            case TOL: return fmt::format("Toler {}", f->tol);
            case SOLAPE: return fmt::format("Solape {}", f->solape);
            case GIRAR_MENU: return f->horizontal ? "Horizont" : "Vertical";
            case GIRAR_LIENZO: return siNo("Rotar", f->girarLienzo);
            case ENDEREZAR: return "Enderezar";
            case SONIDO: return sonidos[f->sonido % 3];
            case TEMA: return temas[f->tema % 4];
            case ESCALA: return fmt::format("Botones {}", static_cast<int>(std::round(f->escala * 100)));
            case TRANSP: return fmt::format("Fondo {}", static_cast<int>(std::round(f->transp * 100)));
            default: return "";
        }
    }

    bool encendido(int a) {
        auto f = m_fields.self();
        if (a >= PESTANA) return f->pestana == a - PESTANA;
        if (a >= LIBRE && a <= TRIANGULO) return f->forma == a - LIBRE;
        switch (a) {
            case DIBUJAR: return f->dibujar;
            case BORRAR: return f->borrar;
            case BALDE: return f->balde;
            case COPIAR: return f->copiando;
            case RELLENO: return f->relleno;
            case ANIMAR: return f->animar;
            case PLAY: return f->play;
            case CEBOLLA: return f->cebolla;
            case OPTIM: return f->optimizar;
            case GIRAR_LIENZO: return f->girarLienzo;
            case TIPO: return f->tipo > 0;
            case PREDIC: return f->predic > 0;
            case OBJS: return f->objetos > 0;
            case ROT: return f->varRot > 0;
            case TAM: return f->varTam > 0;
            case MATIZ: return f->matiz > 0;
            case SATUR: return f->satur > 0;
            case BRILLO: return f->brillo > 0;
            default: return false;
        }
    }

    // Panel negro, botones con el color del tema; los activados van rellenos
    void actualizar() {
        auto f = m_fields.self();
        auto win = CCDirector::get()->getWinSize();
        float e = f->escala;
        auto c = ccc4FFromccc3B(acento());
        ccColor4F negro = {0.05f, 0.05f, 0.06f, f->transp};
        float x0 = win.width, y0 = win.height, x1 = 0, y1 = 0;
        int n = 0, t = 0;
        for (auto& b : f->botones) {
            bool tab = b.pestana == -2;
            bool on = encendido(b.accion);
            if (b.accion < PESTANA) b.label->setString(texto(b.accion).c_str());
            b.label->limitLabelWidth(62.f, 0.38f, 0.1f);
            b.label->setColor(on ? ccColor3B{10, 10, 10} : acento());
            b.caja->clear();
            rect(b.caja, {0, 0}, {68, 24}, on ? c : negro, c);
            b.item->setScale(e);
            b.item->m_baseScale = e;
            if (b.pestana == -1) {
                b.item->setPosition({win.width / 2, win.height - 16});
                continue;
            }
            bool ver = f->abierto && (tab || b.pestana == f->pestana);
            b.item->setVisible(ver);
            if (!ver) continue;
            int i = tab ? t++ : n++;
            CCPoint p = f->horizontal
                ? CCPoint{win.width / 2 + (i - (tab ? 3.5f : 3.f)) * 69.f * e, tab ? 18.f : 18.f + 28.f * e}
                : CCPoint{win.width - (tab ? 37.f : 37.f + 74.f) * e, win.height - 52 - i * 27.f * e};
            b.item->setPosition(p);
            x0 = std::min(x0, p.x - 37 * e);
            x1 = std::max(x1, p.x + 37 * e);
            y0 = std::min(y0, p.y - 15 * e);
            y1 = std::max(y1, p.y + 15 * e);
        }
        f->panel->clear();
        if (f->abierto) rect(f->panel, {x0, y0}, {x1, y1}, {0.f, 0.f, 0.f, f->transp * 0.7f}, c);

        std::string modo = f->dibujar ? "DIBUJANDO" : f->borrar ? "BORRANDO" : f->balde ? "BALDE" : "";
        if (f->copiando) modo = "COPIAR COLOR";
        if (!modo.empty()) {
            modo += fmt::format("  {} {}  al {}%", f->animar ? "cuadro" : "capa", f->capa + 1,
                static_cast<int>(std::round(f->opacidad[f->capa] * 100)));
        }
        f->estado->setString(modo.c_str());
        f->estado->setColor(f->borrar ? ccColor3B{255, 110, 110} : acento());
        f->estado->setPosition({win.width / 2, win.height - 38});
        dibujarBarras();
    }

    CCPoint puntoBarra(int i, float v) {
        auto win = CCDirector::get()->getWinSize();
        if (m_fields->horizontal) return {win.width / 2 - 75 + v * 150, win.height - 60 - i * 28.f};
        return {25.f + i * 40.f, win.height / 2 - 75 + v * 150};
    }

    void dibujarBarras() {
        auto f = m_fields.self();
        f->barras->clear();
        f->textoBarras->setVisible(activo());
        if (!activo()) return;
        float valores[2] = {(f->tam - 0.05f) / 0.95f, (f->opPincel - 0.05f) / 0.95f};
        auto c = ccc4FFromccc3B(acento());
        for (int i = 0; i < 2; i++) {
            f->barras->drawSegment(puntoBarra(i, 0), puntoBarra(i, 1), 6.f, {0.f, 0.f, 0.f, 0.8f});
            f->barras->drawSegment(puntoBarra(i, 0), puntoBarra(i, valores[i]), 3.f, c);
            f->barras->drawDot(puntoBarra(i, valores[i]), 10.f, c);
        }
        auto win = CCDirector::get()->getWinSize();
        f->textoBarras->setColor(acento());
        f->textoBarras->setPosition(f->horizontal
            ? CCPoint{win.width / 2 - 125, win.height - 74}
            : CCPoint{45.f, win.height / 2 - 95});
    }

    int tocaBarra(CCPoint p) {
        for (int i = 0; i < 2; i++) {
            CCPoint a = puntoBarra(i, 0), b = puntoBarra(i, 1);
            if (p.x >= a.x - 14 && p.x <= b.x + 14 && p.y >= a.y - 14 && p.y <= b.y + 14) return i + 1;
        }
        return 0;
    }

    void moverBarra(CCPoint p) {
        auto f = m_fields.self();
        CCPoint a = puntoBarra(f->barraActiva - 1, 0);
        float v = std::clamp((f->horizontal ? p.x - a.x : p.y - a.y) / 150.f, 0.f, 1.f);
        float valor = 0.05f + v * 0.95f;
        if (f->barraActiva == 1) f->tam = valor;
        else f->opPincel = valor;
        dibujarBarras();
    }

    // ================= Botones =================
    void aviso(std::string const& t) { Notification::create(t.c_str())->show(); }
    bool activo() { return m_fields->dibujar || m_fields->borrar || m_fields->balde; }

    void sonar() {
        if (m_fields->sonido == 1) FMODAudioEngine::sharedEngine()->playEffect("counter003.ogg");
        if (m_fields->sonido == 2) FMODAudioEngine::sharedEngine()->playEffect("chestClick.ogg");
    }

    int siguiente(int v) {
        if (v == 0) return 10;
        if (v == 10) return 25;
        if (v >= 100) return 0;
        return v + 25;
    }

    float rotar(float v, std::initializer_list<float> lista) {
        for (float x : lista) if (x > v + 0.001f) return x;
        return *lista.begin();
    }

    void alBoton(CCObject* sender) {
        int a = static_cast<CCNode*>(sender)->getTag();
        auto f = m_fields.self();
        if (a >= PESTANA) f->pestana = a - PESTANA;
        else if (a >= LIBRE && a <= TRIANGULO) f->forma = a - LIBRE;
        else switch (a) {
            case ABRIR: f->abierto = !f->abierto; break;
            case DIBUJAR: cambiarModo(!f->dibujar, false, false); break;
            case BORRAR: cambiarModo(false, !f->borrar, false); break;
            case BALDE: cambiarModo(false, false, !f->balde); break;
            case DESHACER: deshacer(); break;
            case TIPO: f->tipo = (f->tipo + 1) % 3; break;
            case PREDIC: f->predic = f->predic >= 100 ? 0 : f->predic + 25; break;
            case OBJS: f->objetos = static_cast<int>(rotar(f->objetos, {0, 5, 10, 20, 40, 80, 150, 300})); break;
            case RELLENO: f->relleno = !f->relleno; break;
            case COLOR: {
                auto popup = ColorPickPopup::create(f->color);
                popup->setCallback([this](ccColor4B const& c) {
                    m_fields->color = {c.r, c.g, c.b};
                    actualizar();
                });
                popup->show();
                break;
            }
            case COPIAR: f->copiando = !f->copiando; break;
            case FONDO: {
                auto popup = ColorPickPopup::create(f->fondo);
                popup->setCallback([this](ccColor4B const& c) {
                    m_fields->fondo = {c.r, c.g, c.b};
                    m_fields->fondoElegido = true;
                    prepararCanal(1000, m_fields->fondo, 1.f, false);
                });
                popup->show();
                break;
            }
            case ROT: f->varRot = siguiente(f->varRot); break;
            case TAM: f->varTam = siguiente(f->varTam); break;
            case MATIZ: f->matiz = siguiente(f->matiz); break;
            case SATUR: f->satur = siguiente(f->satur); break;
            case BRILLO: f->brillo = siguiente(f->brillo); break;
            case CAPA_MENOS: case CUADRO_MENOS: f->capa = std::max(f->capa - 1, 0); break;
            case CAPA_MAS: f->capa = std::min(f->capa + 1, 98); break;
            case CUADRO_MAS:
                f->capa = std::min(f->capa + 1, 98);
                if (f->capa >= f->cuadros) {
                    f->cuadros = f->capa + 1;
                    Mod::get()->setSavedValue<int>(clave("cuadros"), f->cuadros);
                }
                break;
            case OPAC_MENOS: opacidadCapa(-0.1f); break;
            case OPAC_MAS: opacidadCapa(0.1f); break;
            case SUBIR: moverCapa(1); break;
            case BAJAR: moverCapa(-1); break;
            case ANIMAR:
                f->animar = !f->animar;
                f->play = false;
                if (f->animar && f->capa >= f->cuadros) f->capa = f->cuadros - 1;
                break;
            case DUPLICAR: duplicar(); break;
            case PLAY:
                if (!f->animar) aviso("Primero activa Animar");
                else { f->play = !f->play; f->tiempo = 0.f; }
                break;
            case FPS: f->fps = f->fps >= 24 ? 4 : f->fps + 4; break;
            case CEBOLLA: f->cebolla = !f->cebolla; break;
            case OPTIM: f->optimizar = !f->optimizar; break;
            case TOL: f->tol = rotar(f->tol, {0.5f, 1.f, 2.f, 4.f, 8.f}); break;
            case SOLAPE: f->solape = rotar(f->solape, {1.f, 1.25f, 1.5f, 2.f}); break;
            case GIRAR_MENU:
                f->horizontal = !f->horizontal;
                Mod::get()->setSavedValue<bool>("horizontal", f->horizontal);
                break;
            case GIRAR_LIENZO: f->girarLienzo = !f->girarLienzo; break;
            case ENDEREZAR: enderezar(); break;
            case SONIDO:
                f->sonido = (f->sonido + 1) % 3;
                Mod::get()->setSavedValue<int>("sonido", f->sonido);
                break;
            case TEMA:
                f->tema = (f->tema + 1) % 4;
                Mod::get()->setSavedValue<int>("tema", f->tema);
                break;
            case ESCALA:
                f->escala = rotar(f->escala, {0.8f, 0.9f, 1.f});
                Mod::get()->setSavedValue<float>("escala", f->escala);
                break;
            case TRANSP:
                f->transp = rotar(f->transp, {0.4f, 0.6f, 0.9f, 1.f});
                Mod::get()->setSavedValue<float>("transp", f->transp);
                break;
            default: break;
        }
        sonar();
        actualizar();
    }

    // ================= Modo y HUD =================
    // Esconde la interfaz del juego y la saca de la pantalla para que no tape toques
    void ocultarHUD() {
        auto f = m_fields.self();
        for (auto nodo : CCArrayExt<CCNode*>(this->getChildren())) {
            if (nodo == f->menu || nodo == f->panel || nodo == f->barras || nodo == f->estado || nodo == f->textoBarras) continue;
            bool guardado = false;
            for (auto& r : f->ocultos) if (r.data() == nodo) guardado = true;
            if (!guardado) {
                f->ocultos.push_back(nodo);
                f->posiciones.push_back(nodo->getPosition());
                f->visibles.push_back(nodo->isVisible());
                nodo->setPosition(nodo->getPosition() + CCPoint{0.f, -2000.f});
            }
            nodo->setVisible(false);
        }
    }

    void mostrarHUD() {
        auto f = m_fields.self();
        for (size_t i = 0; i < f->ocultos.size(); i++) {
            f->ocultos[i]->setPosition(f->posiciones[i]);
            f->ocultos[i]->setVisible(f->visibles[i]);
        }
        f->ocultos.clear();
        f->posiciones.clear();
        f->visibles.clear();
    }

    void enderezar() {
        auto win = CCDirector::get()->getWinSize();
        auto capa = m_editorLayer->m_objectLayer;
        CCPoint medio = {win.width / 2, win.height / 2};
        CCPoint centro = capa->convertToNodeSpace(medio);
        capa->setRotation(0.f);
        capa->setPosition(capa->getPosition() + medio - capa->convertToWorldSpace(centro));
    }

    void cambiarModo(bool dibujar, bool borrar, bool balde) {
        auto f = m_fields.self();
        bool antes = activo();
        f->dibujar = dibujar;
        f->borrar = borrar;
        f->balde = balde;
        f->copiando = false;
        reiniciar();
        if (activo() && !antes) {
            this->deselectAll();
            f->capaEditor = m_editorLayer->m_currentLayer;
            m_editorLayer->m_currentLayer = -1;
            ocultarHUD();
        } else if (!activo() && antes) {
            m_editorLayer->m_currentLayer = f->capaEditor;
            enderezar();
            mostrarHUD();
        }
    }

    void cadaCuadro(float dt) {
        if (activo()) ocultarHUD();
        if (m_fields->play) m_fields->tiempo += dt;
        aplicarVista();
    }

    // ================= Capas, opacidad y animacion =================
    std::string clave(std::string const& que) {
        std::string nombre = m_editorLayer->m_level->m_levelName;
        return fmt::format("{}-{}", nombre, que);
    }

    // -1 si el objeto no es del pincel
    float opacidadTrazo(int id) {
        if (id == 1011) return 1.f;
        if (id > 900 && id <= 920) return (id - 900) / 20.f;
        if (id > 940 && id <= 960) return (id - 940) / 20.f;
        return -1.f;
    }

    float verCapa(int capa) {
        auto f = m_fields.self();
        float op = f->opacidad[capa];
        if (!f->animar || capa >= f->cuadros) return op;
        if (f->play) return capa == static_cast<int>(f->tiempo * f->fps) % f->cuadros ? op : 0.f;
        if (capa == f->capa) return op;
        if (f->cebolla && capa == f->capa - 1) return op * 0.25f;
        return 0.f;
    }

    void aplicarVista() {
        auto f = m_fields.self();
        if (!f->listo) return;
        for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
            int capa = obj->m_editorLayer;
            auto base = obj->m_baseColor;
            if (!base || capa < 0 || capa > 98) continue;
            float trazo = opacidadTrazo(base->m_colorID);
            if (trazo < 0.f) continue;
            float op = trazo * verCapa(capa);
            auto alfa = static_cast<GLubyte>(255 * op);
            base->m_opacity = op;
            if (obj->m_detailColor) obj->m_detailColor->m_opacity = op;
            obj->setOpacity(alfa);
            if (obj->m_colorSprite) obj->m_colorSprite->setOpacity(alfa);
        }
        if (f->fondoElegido && m_editorLayer->m_background) {
            m_editorLayer->m_background->setColor(f->fondo);
        }
    }

    void opacidadCapa(float cambio) {
        auto f = m_fields.self();
        float v = std::clamp(f->opacidad[f->capa] + cambio, 0.f, 1.f);
        f->opacidad[f->capa] = v;
        Mod::get()->setSavedValue<float>(clave(fmt::format("op{}", f->capa)), v);
    }

    std::vector<GameObject*> deCapa(int capa) {
        std::vector<GameObject*> lista;
        for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
            if (obj->m_editorLayer == capa) lista.push_back(obj);
        }
        return lista;
    }

    GameObject* copiarObjeto(GameObject* obj) {
        std::string datos = obj->getSaveString(m_editorLayer);
        datos += ";";
        auto nuevos = m_editorLayer->createObjectsFromString(datos, true, true);
        if (!nuevos || nuevos->count() == 0) return nullptr;
        return static_cast<GameObject*>(nuevos->objectAtIndex(0));
    }

    // Vuelve a crear el objeto para que se respete su orden
    void reconstruir(GameObject* obj) {
        Ref<GameObject> viejo = obj;
        auto nuevo = copiarObjeto(obj);
        if (!nuevo) return;
        for (auto& trazo : m_fields->historial) {
            for (auto& r : trazo) if (r.data() == obj) r = nuevo;
        }
        m_editorLayer->removeObject(obj, true);
    }

    void moverCapa(int paso) {
        auto f = m_fields.self();
        int a = f->capa, b = a + paso;
        if (b < 0 || b > 98) return;
        this->deselectAll();
        auto deA = deCapa(a);
        auto deB = deCapa(b);
        auto mover = [this](std::vector<GameObject*> const& lista, int destino) {
            for (auto obj : lista) {
                obj->m_editorLayer = destino;
                obj->m_zOrder = destino + 1;
                reconstruir(obj);
            }
        };
        if (paso > 0) { mover(deB, a); mover(deA, b); }
        else { mover(deA, b); mover(deB, a); }
        std::swap(f->opacidad[a], f->opacidad[b]);
        Mod::get()->setSavedValue<float>(clave(fmt::format("op{}", a)), f->opacidad[a]);
        Mod::get()->setSavedValue<float>(clave(fmt::format("op{}", b)), f->opacidad[b]);
        f->capa = b;
    }

    void duplicar() {
        auto f = m_fields.self();
        if (!f->animar || f->capa >= 98) return aviso("Primero activa Animar");
        this->deselectAll();
        auto origen = deCapa(f->capa);
        int destino = f->capa + 1;
        f->historial.emplace_back();
        for (auto obj : origen) {
            auto nuevo = copiarObjeto(obj);
            if (!nuevo) continue;
            nuevo->m_editorLayer = destino;
            nuevo->m_zOrder = destino + 1;
            f->historial.back().push_back(nuevo);
        }
        f->capa = destino;
        f->cuadros = std::max(f->cuadros, destino + 1);
        Mod::get()->setSavedValue<int>(clave("cuadros"), f->cuadros);
    }

    void deshacer() {
        auto f = m_fields.self();
        if (f->historial.empty()) return aviso("Nada para deshacer");
        this->deselectAll();
        for (auto& obj : f->historial.back()) {
            if (m_editorLayer->m_objects->containsObject(obj.data())) {
                m_editorLayer->removeObject(obj.data(), true);
            }
        }
        f->historial.pop_back();
    }

    // ================= Color =================
    ccHSVValue rgbAHSV(ccColor3B c) {
        float r = c.r / 255.f, g = c.g / 255.f, b = c.b / 255.f;
        float mx = std::max({r, g, b}), mn = std::min({r, g, b});
        float d = mx - mn, h = 0.f;
        if (d > 0.f) {
            if (mx == r) h = 60.f * std::fmod((g - b) / d, 6.f);
            else if (mx == g) h = 60.f * ((b - r) / d + 2.f);
            else h = 60.f * ((r - g) / d + 4.f);
        }
        ccHSVValue hsv;
        hsv.h = h;
        hsv.s = mx > 0.f ? d / mx : 0.f;
        hsv.v = mx;
        hsv.absoluteSaturation = true;
        hsv.absoluteBrightness = false;
        return hsv;
    }

    ccColor3B hsvARGB(float h, float s, float v) {
        h = std::fmod(h + 720.f, 360.f);
        auto canal = [&](float n) {
            float k = std::fmod(n + h / 60.f, 6.f);
            float val = v - v * s * std::max(0.f, std::min({k, 4.f - k, 1.f}));
            return static_cast<GLubyte>(std::round(val * 255.f));
        };
        return {canal(5.f), canal(3.f), canal(1.f)};
    }

    ccColor3B colorDe(GameObject* obj) {
        auto parte = obj->m_baseColor;
        if (!parte) return obj->getColor();
        int id = parte->m_colorID != 0 ? parte->m_colorID : parte->m_defaultColorID;
        ccColor3B base = obj->getColor();
        if (opacidadTrazo(id) >= 0.f) base = {255, 255, 255};
        else if (id == 1010) base = {0, 0, 0};
        else if (auto c = m_editorLayer->m_effectManager->getColorAction(id)) base = c->m_color;
        if (!parte->m_usesHSV && parte->m_hsv.h == 0.f) return base;
        auto v = rgbAHSV(base);
        auto a = parte->m_hsv;
        float s = a.absoluteSaturation ? v.s + a.s : v.s * a.s;
        float br = a.absoluteBrightness ? v.v + a.v : v.v * a.v;
        return hsvARGB(v.h + a.h, std::clamp(s, 0.f, 1.f), std::clamp(br, 0.f, 1.f));
    }

    void copiarColor(CCPoint pos) {
        GameObject* cercano = nullptr;
        float mejor = 30.f;
        for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
            float d = ccpDistance(obj->getPosition(), pos);
            if (d <= mejor) { mejor = d; cercano = obj; }
        }
        if (!cercano) return aviso("No hay ningun objeto ahi");
        m_fields->color = colorDe(cercano);
        m_fields->copiando = false;
        actualizar();
    }

    void prepararCanal(int id, ccColor3B color, float opacidad, bool glow) {
        auto manager = m_editorLayer->m_effectManager;
        auto c = manager->getColorAction(id);
        if (!c) return;
        c->m_color = c->m_fromColor = c->m_toColor = color;
        c->m_fromOpacity = c->m_toOpacity = c->m_currentOpacity = opacidad;
        c->m_blending = glow;
        c->m_duration = 0.f;
        c->m_colorID = id;
        manager->setColorAction(c, id);
        manager->colorActionChanged(c);
        m_editorLayer->m_updateColorSprites = true;
    }

    // ================= Crear y borrar =================
    float azar() {
        return std::uniform_real_distribution<float>(-1.f, 1.f)(m_fields->azar);
    }

    // Cada nivel de opacidad usa su propio canal blanco
    void sello(CCPoint pos, float ex, float ey, float opacidad, float giro, ccHSVValue hsv) {
        auto f = m_fields.self();
        int tipo = m_selectedObjectIndex > 0 ? m_selectedObjectIndex : 211;
        auto obj = m_editorLayer->createObject(tipo, pos, true);
        if (!obj) return;
        obj->updateCustomScaleX(ex);
        obj->updateCustomScaleY(ey);
        obj->setScaleX(ex);
        obj->setScaleY(ey);
        obj->m_scaleX = ex;
        obj->m_scaleY = ey;
        if (giro != 0.f) obj->setRotation(giro);
        obj->m_editorLayer = f->capa;
        obj->m_zOrder = f->capa + 1;

        int nivel = std::clamp(static_cast<int>(std::round(opacidad * 20)), 1, 20);
        bool glow = f->tipo == 2;
        int id = glow ? 940 + nivel : (nivel == 20 ? 1011 : 900 + nivel);
        if (id != 1011) prepararCanal(id, {255, 255, 255}, nivel / 20.f, glow);
        for (auto parte : {obj->m_baseColor, obj->m_detailColor}) {
            if (!parte) continue;
            parte->m_colorID = id;
            parte->m_hsv = hsv;
            parte->m_usesHSV = true;
        }
        if (!f->historial.empty()) f->historial.back().push_back(obj);
    }

    ccHSVValue colorVariado() {
        auto f = m_fields.self();
        auto hsv = rgbAHSV(f->color);
        hsv.h += azar() * 180.f * f->matiz / 100.f;
        hsv.s = std::clamp(hsv.s + azar() * f->satur / 100.f, 0.f, 1.f);
        hsv.v = std::clamp(hsv.v + azar() * 0.6f * f->brillo / 100.f, 0.05f, 1.f);
        while (hsv.h > 180.f) hsv.h -= 360.f;
        while (hsv.h < -180.f) hsv.h += 360.f;
        return hsv;
    }

    void punto(CCPoint pos) {
        auto f = m_fields.self();
        float e = f->tam;
        if (f->varTam > 0) e *= std::pow(3.f, azar() * f->varTam / 100.f);
        float giro = f->varRot > 0 ? azar() * 180.f * f->varRot / 100.f : 0.f;
        auto hsv = colorVariado();
        if (f->tipo > 0) {
            sello(pos, e * 2.6f, e * 2.6f, f->opPincel * 0.1f, giro, hsv);
            sello(pos, e * 1.7f, e * 1.7f, f->opPincel * 0.2f, giro, hsv);
            sello(pos, e, e, f->opPincel * 0.7f, giro, hsv);
        } else {
            sello(pos, e, e, f->opPincel, giro, hsv);
        }
    }

    void borrarEn(CCPoint pos) {
        auto f = m_fields.self();
        float radio = std::max(8.f, f->tam * 30.f);
        std::vector<GameObject*> lista;
        for (auto obj : deCapa(f->capa)) {
            if (ccpDistance(obj->getPosition(), pos) <= radio) lista.push_back(obj);
        }
        for (auto obj : lista) {
            for (auto& trazo : f->historial) {
                trazo.erase(std::remove_if(trazo.begin(), trazo.end(),
                    [obj](Ref<GameObject> const& r) { return r.data() == obj; }), trazo.end());
            }
            m_editorLayer->removeObject(obj, false);
        }
    }

    // Si hay dibujos en capas de arriba, se recrean para que queden encima
    void ordenarTrazo() {
        auto f = m_fields.self();
        std::vector<GameObject*> arriba;
        for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
            auto base = obj->m_baseColor;
            if (obj->m_editorLayer > f->capa && base && opacidadTrazo(base->m_colorID) >= 0.f) arriba.push_back(obj);
        }
        if (arriba.size() > 1500) return;
        std::stable_sort(arriba.begin(), arriba.end(), [](GameObject* a, GameObject* b) {
            return a->m_editorLayer < b->m_editorLayer;
        });
        for (auto obj : arriba) reconstruir(obj);
    }

    // ================= Relleno con objetos estirados =================
    // Con un diamante, Solape 2 cubre cada franja sin huecos
    void crearFranjas(std::vector<Franja> const& lista) {
        auto f = m_fields.self();
        int n = 0;
        for (auto& r : lista) {
            if (++n > 1500) break;
            float ex = (r.x1 - r.x0) / 30.f * f->solape;
            float ey = (r.y1 - r.y0) / 30.f * f->solape;
            sello({(r.x0 + r.x1) / 2, (r.y0 + r.y1) / 2}, ex, ey, f->opPincel, 0.f, colorVariado());
        }
    }

    void rellenarPoligono(std::vector<CCPoint> const& t) {
        auto f = m_fields.self();
        float alto = std::clamp(30.f * f->tam, 4.f, 30.f);
        float ymin = t.front().y, ymax = ymin;
        for (auto& p : t) { ymin = std::min(ymin, p.y); ymax = std::max(ymax, p.y); }
        if ((ymax - ymin) / alto > 500) return aviso("Area muy grande: agranda el pincel");
        std::vector<Franja> lista;
        for (float y = ymin; y < ymax; y += alto) {
            float medio = y + alto / 2;
            std::vector<float> cortes;
            for (size_t i = 0; i < t.size(); i++) {
                CCPoint a = t[i], b = t[(i + 1) % t.size()];
                if ((a.y > medio) != (b.y > medio)) cortes.push_back(a.x + (medio - a.y) * (b.x - a.x) / (b.y - a.y));
            }
            std::sort(cortes.begin(), cortes.end());
            for (size_t i = 0; i + 1 < cortes.size(); i += 2) {
                agregarFranja(lista, {cortes[i], cortes[i + 1], y, y + alto});
            }
        }
        crearFranjas(lista);
    }

    void rellenar(CCPoint toque) {
        auto f = m_fields.self();
        auto win = CCDirector::get()->getWinSize();
        CCPoint a = enElNivel({0, 0});
        CCPoint b = a;
        for (CCPoint e : {CCPoint{win.width, 0}, CCPoint{0, win.height}, CCPoint{win.width, win.height}}) {
            CCPoint p = enElNivel(e);
            a = CCPoint(std::min(a.x, p.x), std::min(a.y, p.y));
            b = CCPoint(std::max(b.x, p.x), std::max(b.y, p.y));
        }
        float celda = std::clamp(30.f * f->tam, 5.f, 30.f);
        int cols = static_cast<int>((b.x - a.x) / celda) + 1;
        int filas = static_cast<int>((b.y - a.y) / celda) + 1;
        if (cols * filas > 30000) return aviso("Acercate o agranda el pincel");

        std::vector<char> lleno(cols * filas, 0);
        for (auto obj : deCapa(f->capa)) {
            CCPoint p = obj->getPosition();
            float giro = obj->getRotation() * 0.0174533f;
            float mx = 15.f * std::abs(obj->getScaleX()) + celda * 0.35f;
            float my = 15.f * std::abs(obj->getScaleY()) + celda * 0.35f;
            float r = std::max(mx, my);
            int x0 = std::max(0, static_cast<int>((p.x - r - a.x) / celda));
            int x1 = std::min(cols - 1, static_cast<int>((p.x + r - a.x) / celda));
            int y0 = std::max(0, static_cast<int>((p.y - r - a.y) / celda));
            int y1 = std::min(filas - 1, static_cast<int>((p.y + r - a.y) / celda));
            for (int y = y0; y <= y1; y++) {
                for (int x = x0; x <= x1; x++) {
                    float dx = a.x + (x + 0.5f) * celda - p.x;
                    float dy = a.y + (y + 0.5f) * celda - p.y;
                    // Se mide en la orientacion del objeto, que puede estar estirado
                    float u = dx * std::cos(giro) - dy * std::sin(giro);
                    float v = dx * std::sin(giro) + dy * std::cos(giro);
                    if (std::abs(u) <= mx && std::abs(v) <= my) lleno[y * cols + x] = 1;
                }
            }
        }

        int sx = static_cast<int>((toque.x - a.x) / celda);
        int sy = static_cast<int>((toque.y - a.y) / celda);
        if (sx < 0 || sy < 0 || sx >= cols || sy >= filas || lleno[sy * cols + sx]) return aviso("Toca un espacio vacio");
        std::vector<int> pila = {sy * cols + sx};
        std::vector<int> zona;
        lleno[pila[0]] = 1;
        while (!pila.empty()) {
            int i = pila.back();
            pila.pop_back();
            zona.push_back(i);
            int x = i % cols, y = i / cols;
            if (x == 0 || y == 0 || x == cols - 1 || y == filas - 1) return aviso("La zona no esta cerrada");
            for (int v : {i - 1, i + 1, i - cols, i + cols}) {
                if (!lleno[v]) { lleno[v] = 1; pila.push_back(v); }
            }
            if (zona.size() > 6000) return aviso("Zona muy grande: agranda el pincel");
        }
        // Junta las celdas vecinas en rectangulos
        std::sort(zona.begin(), zona.end());
        std::vector<Franja> lista;
        for (size_t i = 0; i < zona.size();) {
            size_t j = i;
            while (j + 1 < zona.size() && zona[j + 1] == zona[j] + 1) j++;
            int x = zona[i] % cols, y = zona[i] / cols;
            float px = a.x + x * celda, py = a.y + y * celda;
            agregarFranja(lista, {px, px + (j - i + 1) * celda, py, py + celda});
            i = j + 1;
        }
        f->historial.emplace_back();
        crearFranjas(lista);
        ordenarTrazo();
    }

    // ================= Trazo y formas =================
    float medir(std::vector<CCPoint> const& t) {
        float total = 0.f;
        for (size_t i = 1; i < t.size(); i++) total += ccpDistance(t[i - 1], t[i]);
        return total;
    }

    std::vector<CCPoint> repartir(std::vector<CCPoint> const& t, int n) {
        std::vector<float> largo = {0.f};
        for (size_t i = 1; i < t.size(); i++) largo.push_back(largo.back() + ccpDistance(t[i - 1], t[i]));
        if (n < 2 || largo.back() <= 0.f) return {t.front()};
        std::vector<CCPoint> res;
        size_t j = 1;
        for (int i = 0; i < n; i++) {
            float d = largo.back() * i / (n - 1);
            while (j < t.size() - 1 && largo[j] < d) j++;
            float tramo = largo[j] - largo[j - 1];
            float k = tramo > 0.f ? std::clamp((d - largo[j - 1]) / tramo, 0.f, 1.f) : 0.f;
            res.push_back(t[j - 1] + (t[j] - t[j - 1]) * k);
        }
        return res;
    }

    // Deja solo los puntos donde el trazo cambia de direccion
    std::vector<CCPoint> simplificar(std::vector<CCPoint> const& t, float tol) {
        if (t.size() < 3) return t;
        CCPoint a = t.front(), b = t.back();
        float largo = ccpDistance(a, b), peor = 0.f;
        size_t corte = 0;
        for (size_t i = 1; i + 1 < t.size(); i++) {
            float d = largo > 0.01f
                ? std::abs((b.x - a.x) * (a.y - t[i].y) - (a.x - t[i].x) * (b.y - a.y)) / largo
                : ccpDistance(a, t[i]);
            if (d > peor) { peor = d; corte = i; }
        }
        if (peor <= tol) return {a, b};
        auto uno = simplificar({t.begin(), t.begin() + corte + 1}, tol);
        auto dos = simplificar({t.begin() + corte, t.end()}, tol);
        uno.insert(uno.end(), dos.begin() + 1, dos.end());
        return uno;
    }

    // Las formas se calculan en pantalla para que sigan la vista rotada
    std::vector<CCPoint> figura(CCPoint a, CCPoint b) {
        std::vector<CCPoint> p;
        int forma = m_fields->forma;
        if (forma == 1) p = {a, b};
        else if (forma == 2) p = {a, {b.x, a.y}, b, {a.x, b.y}, a};
        else if (forma == 5) p = {{a.x, a.y}, {(a.x + b.x) / 2, b.y}, {b.x, a.y}, {a.x, a.y}};
        else {
            CCPoint c = forma == 3 ? a : (a + b) * 0.5f;
            float rx = forma == 3 ? ccpDistance(a, b) : std::abs(b.x - a.x) / 2;
            float ry = forma == 3 ? rx : std::abs(b.y - a.y) / 2;
            for (int i = 0; i <= 64; i++) {
                float g = i * 6.2831853f / 64.f;
                p.push_back({c.x + std::cos(g) * rx, c.y + std::sin(g) * ry});
            }
        }
        for (auto& q : p) q = enElNivel(q);
        return p;
    }

    void predecir() {
        auto f = m_fields.self();
        if (f->predic == 0 || f->trazo.size() < 3) return;
        float total = medir(f->trazo);
        auto p = repartir(f->trazo, 64);
        if (p.size() < 64) return;
        auto ideal = p;
        CCPoint a = p.front(), b = p.back();
        if (ccpDistance(a, b) > total * 0.88f) {
            for (int i = 0; i < 64; i++) ideal[i] = a + (b - a) * (i / 63.f);
        } else if (ccpDistance(a, b) < total * 0.25f && total > 40.f) {
            CCPoint centro = {0, 0};
            for (auto& q : p) centro = centro + q;
            centro = centro * (1.f / 64.f);
            float radio = 0.f;
            for (auto& q : p) radio += ccpDistance(centro, q);
            radio /= 64.f;
            for (int i = 0; i < 64; i++) {
                float d = ccpDistance(centro, p[i]);
                if (d > 0.f) ideal[i] = centro + (p[i] - centro) * (radio / d);
            }
            ideal[63] = ideal[0];
        } else {
            for (int vuelta = 0; vuelta < 25; vuelta++) {
                for (int i = 1; i < 63; i++) ideal[i] = (ideal[i - 1] + ideal[i] * 2.f + ideal[i + 1]) * 0.25f;
            }
        }
        float k = f->predic / 100.f;
        for (int i = 0; i < 64; i++) p[i] = p[i] + (ideal[i] - p[i]) * k;
        f->trazo = p;
    }

    bool cerrado(std::vector<CCPoint> const& t) {
        return t.size() > 2 && ccpDistance(t.front(), t.back()) < medir(t) * 0.2f;
    }

    void terminarTrazo() {
        auto f = m_fields.self();
        if (f->trazo.empty()) return;
        if (f->forma == 0) predecir();
        f->historial.emplace_back();
        if (f->relleno && cerrado(f->trazo)) rellenarPoligono(f->trazo);
        // Optimizado: un objeto estirado por cada tramo recto (ideal con bloques cuadrados)
        if (f->optimizar && f->tipo == 0 && f->objetos == 0 && medir(f->trazo) > 1.f) {
            auto p = simplificar(f->trazo, f->tol);
            for (size_t i = 1; i < p.size(); i++) {
                CCPoint d = p[i] - p[i - 1];
                float ex = (ccpDistance(p[i - 1], p[i]) + 30.f * f->tam) / 30.f;
                float giro = -std::atan2(d.y, d.x) * 57.29578f;
                sello((p[i - 1] + p[i]) * 0.5f, ex, f->tam, f->opPincel, giro, colorVariado());
            }
        } else {
            int n = f->objetos;
            if (n == 0) n = static_cast<int>(medir(f->trazo) / std::max(1.5f, 15.f * f->tam)) + 1;
            n = std::min(n, f->tipo > 0 ? 500 : 1500);
            for (auto& p : repartir(f->trazo, n)) punto(p);
        }
        ordenarTrazo();
    }

    void redibujarVista() {
        auto f = m_fields.self();
        f->vista->clear();
        auto color = ccc4FFromccc3B(f->color);
        color.a = f->opPincel * f->opacidad[f->capa];
        for (size_t i = 1; i < f->trazo.size(); i++) {
            f->vista->drawSegment(f->trazo[i - 1], f->trazo[i], 15.f * f->tam, color);
        }
    }

    // ================= Dedos =================
    void reiniciar() {
        auto f = m_fields.self();
        f->trazo.clear();
        if (f->vista) f->vista->clear();
        f->dedo1 = f->dedo2 = f->dedoBarra = nullptr;
        f->gesto = false;
    }

    CCPoint enElNivel(CCPoint pantalla) {
        return m_editorLayer->m_objectLayer->convertToNodeSpace(pantalla);
    }

    bool ccTouchBegan(CCTouch* toque, CCEvent* evento) {
        auto f = m_fields.self();
        CCPoint p = toque->getLocation();
        if (f->copiando) {
            f->dedoCopia = toque;
            copiarColor(enElNivel(p));
            return true;
        }
        if (!activo()) return EditorUI::ccTouchBegan(toque, evento);

        int barra = tocaBarra(p);
        if (barra && !f->dedo1) {
            f->dedoBarra = toque;
            f->barraActiva = barra;
            moverBarra(p);
            return true;
        }
        if (!f->dedo1 && !f->gesto) {
            f->dedo1 = toque;
            f->inicio = p;
            if (f->borrar) {
                borrarEn(enElNivel(p));
                return true;
            }
            if (!f->vista) {
                f->vista = CCDrawNode::create();
                m_editorLayer->m_objectLayer->addChild(f->vista, 10000);
            }
            f->trazo = {enElNivel(p)};
            return true;
        }
        if (f->dedo1 && !f->dedo2) {
            f->dedo2 = toque;
            f->gesto = true;
            f->trazo.clear();
            if (f->vista) f->vista->clear();
            return true;
        }
        return false;
    }

    void ccTouchMoved(CCTouch* toque, CCEvent* evento) {
        auto f = m_fields.self();
        if (toque == f->dedoCopia) return;
        if (!activo()) return EditorUI::ccTouchMoved(toque, evento);
        if (toque == f->dedoBarra) return moverBarra(toque->getLocation());
        if (f->gesto) {
            if (f->dedo1 && f->dedo2) moverVista(toque);
            return;
        }
        if (toque != f->dedo1) return;
        if (f->borrar) return borrarEn(enElNivel(toque->getLocation()));
        if (!f->dibujar || f->trazo.empty()) return;

        if (f->forma > 0) {
            f->trazo = figura(f->inicio, toque->getLocation());
        } else {
            CCPoint previo = f->trazo.back();
            float seguir = 1.f - 0.8f * f->predic / 100.f;
            CCPoint nuevo = previo + (enElNivel(toque->getLocation()) - previo) * seguir;
            if (ccpDistance(previo, nuevo) < 0.5f) return;
            f->trazo.push_back(nuevo);
        }
        redibujarVista();
    }

    // Dos dedos: mover, zoom y rotar
    void moverVista(CCTouch* toque) {
        auto d1 = m_fields->dedo1;
        auto d2 = m_fields->dedo2;
        if (toque != d1 && toque != d2) return;
        auto otro = toque == d1 ? d2 : d1;
        CCPoint antes = toque->getPreviousLocation();
        CCPoint ahora = toque->getLocation();
        CCPoint fijo = otro->getLocation();
        float distAntes = ccpDistance(antes, fijo);
        float distAhora = ccpDistance(ahora, fijo);
        auto capa = m_editorLayer->m_objectLayer;
        CCPoint centro = capa->convertToNodeSpace((antes + fijo) * 0.5f);
        float giro = capa->getRotation();
        if (distAntes > 10.f) {
            this->updateZoom(std::clamp(capa->getScale() * distAhora / distAntes, 0.1f, 4.f));
            if (m_fields->girarLienzo) {
                float delta = std::atan2(ahora.y - fijo.y, ahora.x - fijo.x)
                    - std::atan2(antes.y - fijo.y, antes.x - fijo.x);
                while (delta > 3.14159f) delta -= 6.28318f;
                while (delta < -3.14159f) delta += 6.28318f;
                giro -= delta * 57.29578f;
            }
        }
        capa->setRotation(giro);
        capa->setPosition(capa->getPosition() + (ahora + fijo) * 0.5f - capa->convertToWorldSpace(centro));
    }

    void soltar(CCTouch* toque) {
        auto f = m_fields.self();
        if (toque == f->dedoBarra) { f->dedoBarra = nullptr; return; }
        if (toque == f->dedo1) f->dedo1 = nullptr;
        else if (toque == f->dedo2) f->dedo2 = nullptr;
        if (!f->dedo1 && !f->dedo2) reiniciar();
    }

    void ccTouchEnded(CCTouch* toque, CCEvent* evento) {
        auto f = m_fields.self();
        if (toque == f->dedoCopia) { f->dedoCopia = nullptr; return; }
        if (!activo()) return EditorUI::ccTouchEnded(toque, evento);
        if (!f->gesto && toque == f->dedo1) {
            if (f->dibujar) {
                if (f->forma > 0) f->trazo = figura(f->inicio, toque->getLocation());
                else f->trazo.push_back(enElNivel(toque->getLocation()));
                terminarTrazo();
            } else if (f->balde) {
                rellenar(enElNivel(toque->getLocation()));
            }
        }
        soltar(toque);
    }

    void ccTouchCancelled(CCTouch* toque, CCEvent* evento) {
        auto f = m_fields.self();
        if (toque == f->dedoCopia) { f->dedoCopia = nullptr; return; }
        if (!activo()) return EditorUI::ccTouchCancelled(toque, evento);
        soltar(toque);
    }
};

class $modify(MiNivel, LevelEditorLayer) {
    void updateVisibility(float dt) {
        LevelEditorLayer::updateVisibility(dt);
        if (m_editorUI) static_cast<MiEditor*>(m_editorUI)->aplicarVista();
    }
};
