#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/ColorPickPopup.hpp>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <random>
#include <vector>

using namespace geode::prelude;
using Reloj = std::chrono::steady_clock;

class $modify(MiEditor, EditorUI) {
    struct Fields {
        bool dibujar = false, borrar = false, copiando = false;
        bool predictivo = true, gesto = false, corregido = false;
        int capa = 0, barraActiva = 0;
        int varRot = 0, varTam = 0, varTono = 0;
        short capaEditor = -1;
        float tam = 0.2f;
        std::array<float, 99> opacidad{};
        CCTouch* dedo1 = nullptr;
        CCTouch* dedo2 = nullptr;
        CCTouch* dedoBarra = nullptr;
        CCTouch* dedoCopia = nullptr;
        std::vector<CCPoint> trazo;
        std::vector<Ref<CCNode>> ocultos;
        std::vector<std::vector<Ref<GameObject>>> historial;
        CCMenu* menuAbrir = nullptr;
        CCMenu* panel = nullptr;
        CCDrawNode* barras = nullptr;
        CCDrawNode* vista = nullptr;
        CCLabelBMFont* textoBarras = nullptr;
        CCLabelBMFont* textoCapa = nullptr;
        CCSprite* muestra = nullptr;
        ButtonSprite* bDibujar = nullptr;
        ButtonSprite* bBorrar = nullptr;
        ButtonSprite* bPred = nullptr;
        ButtonSprite* bRot = nullptr;
        ButtonSprite* bTam = nullptr;
        ButtonSprite* bTono = nullptr;
        ccColor3B color = {255, 255, 255};
        std::mt19937 azar{std::random_device{}()};
        Reloj::time_point ultimoMov;
        CCPoint ancla;
    };

    // ================= Interfaz =================
    bool init(LevelEditorLayer* nivel) {
        if (!EditorUI::init(nivel)) return false;
        m_fields->opacidad.fill(-1.f);
        auto win = CCDirector::get()->getWinSize();

        auto abrir = CCMenu::create();
        abrir->setPosition({0, 0});
        boton(abrir, "Pincel", menu_selector(MiEditor::alAbrir), {win.width / 2, win.height - 20});
        this->addChild(abrir, 200);
        m_fields->menuAbrir = abrir;

        auto panel = CCMenu::create();
        panel->setPosition({0, 0});
        float a = win.width - 45, b = win.width - 135, y = win.height - 55;
        m_fields->bDibujar = boton(panel, "Dibujar", menu_selector(MiEditor::alDibujar), {a, y});
        m_fields->bBorrar = boton(panel, "Borrar", menu_selector(MiEditor::alBorrar), {a, y - 30});
        boton(panel, "Copiar", menu_selector(MiEditor::alCopiar), {a, y - 60});
        boton(panel, "Deshacer", menu_selector(MiEditor::alDeshacer), {a, y - 90});
        boton(panel, "Capa +", menu_selector(MiEditor::alCapaMas), {a, y - 120});
        m_fields->bPred = boton(panel, "Predic: SI", menu_selector(MiEditor::alPredictivo), {b, y});
        m_fields->bRot = boton(panel, "Rot: 0%", menu_selector(MiEditor::alVarRot), {b, y - 30});
        m_fields->bTam = boton(panel, "Tam: 0%", menu_selector(MiEditor::alVarTam), {b, y - 60});
        m_fields->bTono = boton(panel, "Tono: 0%", menu_selector(MiEditor::alVarTono), {b, y - 90});
        boton(panel, "Capa -", menu_selector(MiEditor::alCapaMenos), {b, y - 120});

        auto muestra = CCSprite::createWithSpriteFrameName("GJ_colorBtn_001.png");
        muestra->setScale(0.6f);
        auto colorBtn = CCMenuItemSpriteExtra::create(muestra, this, menu_selector(MiEditor::alColor));
        colorBtn->setPosition({a, y - 155});
        panel->addChild(colorBtn);
        m_fields->muestra = muestra;

        auto textoCapa = CCLabelBMFont::create("", "bigFont.fnt");
        textoCapa->setScale(0.3f);
        textoCapa->setPosition({b, y - 155});
        panel->addChild(textoCapa);
        m_fields->textoCapa = textoCapa;
        panel->setVisible(false);
        this->addChild(panel, 200);
        m_fields->panel = panel;

        auto barras = CCDrawNode::create();
        this->addChild(barras, 200);
        m_fields->barras = barras;
        auto textoBarras = CCLabelBMFont::create("", "bigFont.fnt");
        textoBarras->setScale(0.3f);
        textoBarras->setPosition({52.f, win.height / 2 - 95});
        this->addChild(textoBarras, 200);
        m_fields->textoBarras = textoBarras;

        actualizarTextos();
        this->schedule(schedule_selector(MiEditor::cadaCuadro));
        return true;
    }

    ButtonSprite* boton(CCMenu* menu, const char* texto, SEL_MenuHandler accion, CCPoint pos) {
        auto sprite = ButtonSprite::create(texto);
        sprite->setScale(0.5f);
        auto item = CCMenuItemSpriteExtra::create(sprite, this, accion);
        item->setPosition(pos);
        menu->addChild(item);
        return sprite;
    }

    void aviso(std::string const& texto) {
        Notification::create(texto.c_str())->show();
    }

    bool activo() {
        return m_fields->dibujar || m_fields->borrar;
    }

    void poner(ButtonSprite* b, std::string const& texto) {
        b->setString(texto.c_str());
    }

    void actualizarTextos() {
        auto f = m_fields.self();
        poner(f->bDibujar, f->dibujar ? "Listo" : "Dibujar");
        poner(f->bBorrar, f->borrar ? "Listo" : "Borrar");
        poner(f->bPred, f->predictivo ? "Predic: SI" : "Predic: NO");
        poner(f->bRot, fmt::format("Rot: {}%", f->varRot));
        poner(f->bTam, fmt::format("Tam: {}%", f->varTam));
        poner(f->bTono, fmt::format("Tono: {}%", f->varTono));
        int op = static_cast<int>(std::round(opacidadCapa(f->capa) * 100));
        auto capa = fmt::format("Capa {}: {}%", f->capa + 1, op);
        f->textoCapa->setString(capa.c_str());
        dibujarBarras();
    }

    // ---------- Barras verticales (tamano y opacidad) ----------
    float baseBarra() {
        return CCDirector::get()->getWinSize().height / 2 - 75;
    }

    void dibujarBarras() {
        auto f = m_fields.self();
        f->barras->clear();
        f->textoBarras->setVisible(activo());
        if (!activo()) return;
        float y = baseBarra();
        float valores[2] = {(f->tam - 0.05f) / 0.95f, (opacidadCapa(f->capa) - 0.05f) / 0.95f};
        for (int i = 0; i < 2; i++) {
            float x = 30.f + i * 45.f;
            f->barras->drawSegment({x, y}, {x, y + 150}, 5.f, {0.f, 0.f, 0.f, 0.6f});
            f->barras->drawDot({x, y + 150 * valores[i]}, 11.f, {1.f, 1.f, 1.f, 1.f});
        }
        auto t = fmt::format("Tam   Opac");
        f->textoBarras->setString(t.c_str());
    }

    void moverBarra(float yDedo) {
        auto f = m_fields.self();
        float v = std::clamp((yDedo - baseBarra()) / 150.f, 0.f, 1.f);
        float valor = 0.05f + v * 0.95f;
        if (f->barraActiva == 1) f->tam = valor;
        else prepararCanal(f->capa, valor);
        actualizarTextos();
    }

    // ---------- Ocultar el HUD del juego ----------
    void ocultarHUD() {
        auto f = m_fields.self();
        for (auto nodo : CCArrayExt<CCNode*>(this->getChildren())) {
            if (nodo == f->menuAbrir || nodo == f->panel || nodo == f->barras || nodo == f->textoBarras) continue;
            if (!nodo->isVisible()) continue;
            nodo->setVisible(false);
            f->ocultos.push_back(nodo);
        }
    }

    void cambiarModo(bool dibujar, bool borrar) {
        auto f = m_fields.self();
        bool antes = activo();
        f->dibujar = dibujar;
        f->borrar = borrar;
        f->copiando = false;
        reiniciar();
        if (activo() && !antes) {
            this->deselectAll();
            // Ver todas las capas juntas, como en Ibis Paint
            f->capaEditor = m_editorLayer->m_currentLayer;
            m_editorLayer->m_currentLayer = -1;
            ocultarHUD();
        } else if (!activo() && antes) {
            m_editorLayer->m_currentLayer = f->capaEditor;
            for (auto& nodo : f->ocultos) nodo->setVisible(true);
            f->ocultos.clear();
        }
        actualizarTextos();
    }

    // Corre en cada cuadro
    void cadaCuadro(float) {
        auto f = m_fields.self();
        if (activo()) ocultarHUD();

        // Aplica la opacidad de cada capa en el editor
        for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
            if (!obj->m_baseColor) continue;
            int id = obj->m_baseColor->m_colorID;
            if (id < 900 || id > 998) continue;
            auto alfa = static_cast<GLubyte>(255 * opacidadCapa(id - 900));
            obj->setOpacity(alfa);
            if (obj->m_colorSprite) obj->m_colorSprite->setOpacity(alfa);
        }

        // Trazo predictivo: dedo quieto sin soltar
        if (!f->predictivo || !f->dibujar || !f->dedo1 || f->gesto) return;
        if (f->corregido || f->trazo.size() < 3) return;
        auto quieto = std::chrono::duration_cast<std::chrono::milliseconds>(
            Reloj::now() - f->ultimoMov).count();
        if (quieto < 450) return;
        corregirForma();
        f->corregido = true;
        redibujarVista();
    }

    // ================= Botones =================
    void alAbrir(CCObject*) {
        m_fields->panel->setVisible(!m_fields->panel->isVisible());
    }

    void alDibujar(CCObject*) { cambiarModo(!m_fields->dibujar, false); }
    void alBorrar(CCObject*) { cambiarModo(false, !m_fields->borrar); }

    void alCopiar(CCObject*) {
        m_fields->copiando = true;
        aviso("Toca un objeto para copiar su color");
    }

    void alPredictivo(CCObject*) {
        m_fields->predictivo = !m_fields->predictivo;
        actualizarTextos();
    }

    int siguiente(int v) {
        if (v == 0) return 10;
        if (v == 10) return 25;
        if (v >= 100) return 0;
        return v + 25;
    }

    void alVarRot(CCObject*) { m_fields->varRot = siguiente(m_fields->varRot); actualizarTextos(); }
    void alVarTam(CCObject*) { m_fields->varTam = siguiente(m_fields->varTam); actualizarTextos(); }
    void alVarTono(CCObject*) { m_fields->varTono = siguiente(m_fields->varTono); actualizarTextos(); }

    void alCapaMas(CCObject*) {
        m_fields->capa = std::min(m_fields->capa + 1, 98);
        actualizarTextos();
    }

    void alCapaMenos(CCObject*) {
        m_fields->capa = std::max(m_fields->capa - 1, 0);
        actualizarTextos();
    }

    void alColor(CCObject*) {
        auto popup = ColorPickPopup::create(m_fields->color);
        popup->setCallback([this](ccColor4B const& c) {
            ponerColor({c.r, c.g, c.b});
        });
        popup->show();
    }

    void ponerColor(ccColor3B c) {
        m_fields->color = c;
        m_fields->muestra->setColor(c);
    }

    void alDeshacer(CCObject*) {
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

    // ================= Capas =================
    float opacidadCapa(int capa) {
        auto& guardada = m_fields->opacidad[capa];
        if (guardada < 0.f) {
            auto c = m_editorLayer->m_effectManager->getColorAction(900 + capa);
            guardada = (c && c->m_fromOpacity > 0.f) ? std::min(c->m_fromOpacity, 1.f) : 1.f;
        }
        return guardada;
    }

    // Guarda la opacidad en un canal blanco por capa (asi se ve al jugar)
    void prepararCanal(int capa, float opacidad) {
        m_fields->opacidad[capa] = opacidad;
        auto manager = m_editorLayer->m_effectManager;
        auto c = manager->getColorAction(900 + capa);
        if (!c) return;
        ccColor3B blanco = {255, 255, 255};
        c->m_color = c->m_fromColor = c->m_toColor = blanco;
        c->m_fromOpacity = c->m_toOpacity = c->m_currentOpacity = opacidad;
        c->m_duration = 0.f;
        c->m_colorID = 900 + capa;
        manager->setColorAction(c, 900 + capa);
        m_editorLayer->m_updateColorSprites = true;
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
        if (id == 1011 || (id >= 900 && id < 999)) base = {255, 255, 255};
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
        ponerColor(colorDe(cercano));
        m_fields->copiando = false;
        aviso("Color copiado");
    }

    // ================= Dibujar y borrar =================
    float azar() {
        return std::uniform_real_distribution<float>(-1.f, 1.f)(m_fields->azar);
    }

    void pintar(GJSpriteColor* parte, int id, ccHSVValue hsv) {
        if (!parte) return;
        parte->m_colorID = id;
        parte->m_hsv = hsv;
        parte->m_usesHSV = true;
    }

    void punto(CCPoint pos) {
        auto f = m_fields.self();
        int tipo = m_selectedObjectIndex > 0 ? m_selectedObjectIndex : 211;
        auto obj = m_editorLayer->createObject(tipo, pos, true);
        if (!obj) return;
        float escala = std::max(0.02f, f->tam * (1.f + azar() * f->varTam / 100.f * 0.8f));
        obj->updateCustomScaleX(escala);
        obj->updateCustomScaleY(escala);
        if (f->varRot > 0) obj->setRotation(azar() * 180.f * f->varRot / 100.f);
        obj->m_editorLayer = f->capa;

        auto hsv = rgbAHSV(f->color);
        if (f->varTono > 0) {
            hsv.h += azar() * 180.f * f->varTono / 100.f;
            hsv.v *= 1.f - std::abs(azar()) * 0.4f * f->varTono / 100.f;
        }
        while (hsv.h > 180.f) hsv.h -= 360.f;
        while (hsv.h < -180.f) hsv.h += 360.f;
        pintar(obj->m_baseColor, 900 + f->capa, hsv);
        pintar(obj->m_detailColor, 900 + f->capa, hsv);
        if (!f->historial.empty()) f->historial.back().push_back(obj);
    }

    // Borra solo en la capa activa, como en Ibis Paint
    void borrarEn(CCPoint pos) {
        auto f = m_fields.self();
        float radio = std::max(8.f, f->tam * 30.f);
        std::vector<GameObject*> lista;
        for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
            if (obj->m_editorLayer != f->capa) continue;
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

    // ================= Trazo =================
    void corregirForma() {
        auto& t = m_fields->trazo;
        CCPoint a = t.front(), b = t.back();
        float largo = 0.f;
        for (size_t i = 1; i < t.size(); i++) largo += ccpDistance(t[i - 1], t[i]);
        if (ccpDistance(a, b) > largo * 0.88f) {
            t = {a, b};
        } else if (ccpDistance(a, b) < largo * 0.25f) {
            CCPoint centro = {0, 0};
            for (auto& p : t) centro = centro + p;
            centro = centro * (1.f / t.size());
            float radio = 0.f;
            for (auto& p : t) radio += ccpDistance(centro, p);
            radio /= t.size();
            t.clear();
            for (int i = 0; i <= 48; i++) {
                float ang = i * 6.2831853f / 48.f;
                t.push_back({centro.x + std::cos(ang) * radio, centro.y + std::sin(ang) * radio});
            }
        } else {
            for (int vuelta = 0; vuelta < 8; vuelta++) {
                for (size_t i = 1; i + 1 < t.size(); i++) {
                    t[i] = (t[i - 1] + t[i] * 2.f + t[i + 1]) * 0.25f;
                }
            }
        }
    }

    void redibujarVista() {
        auto f = m_fields.self();
        f->vista->clear();
        auto color = ccc4FFromccc3B(f->color);
        color.a = opacidadCapa(f->capa);
        for (size_t i = 1; i < f->trazo.size(); i++) {
            f->vista->drawSegment(f->trazo[i - 1], f->trazo[i], 15.f * f->tam, color);
        }
    }

    void terminarTrazo() {
        auto f = m_fields.self();
        auto& t = f->trazo;
        if (t.empty()) return;
        float opacidad = opacidadCapa(f->capa);
        prepararCanal(f->capa, opacidad);
        f->historial.emplace_back();
        float paso = std::max(1.5f, 30.f * f->tam * (opacidad < 1.f ? 0.9f : 0.5f));
        punto(t.front());
        float falta = paso;
        for (size_t i = 1; i < t.size(); i++) {
            CCPoint a = t[i - 1];
            float d = ccpDistance(a, t[i]);
            while (d >= falta) {
                a = a + (t[i] - a) * (falta / d);
                punto(a);
                d -= falta;
                falta = paso;
            }
            falta -= d;
        }
    }

    // ================= Dedos =================
    void reiniciar() {
        auto f = m_fields.self();
        f->trazo.clear();
        if (f->vista) f->vista->clear();
        f->dedo1 = f->dedo2 = f->dedoBarra = nullptr;
        f->gesto = f->corregido = false;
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

        // Toco una de las barras
        float y = baseBarra();
        if (!f->dedo1 && p.x < 100.f && p.y > y - 15 && p.y < y + 165) {
            f->dedoBarra = toque;
            f->barraActiva = p.x < 52.f ? 1 : 2;
            moverBarra(p.y);
            return true;
        }
        if (!f->dedo1 && !f->gesto) {
            f->dedo1 = toque;
            f->ancla = p;
            f->ultimoMov = Reloj::now();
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
        if (toque == f->dedoBarra) return moverBarra(toque->getLocation().y);
        if (f->gesto) {
            if (f->dedo1 && f->dedo2) moverVista(toque);
            return;
        }
        if (toque != f->dedo1) return;
        if (f->borrar) return borrarEn(enElNivel(toque->getLocation()));
        if (f->corregido || f->trazo.empty()) return;

        if (ccpDistance(toque->getLocation(), f->ancla) > 8.f) {
            f->ancla = toque->getLocation();
            f->ultimoMov = Reloj::now();
        }
        CCPoint previo = f->trazo.back();
        CCPoint nuevo = previo + (enElNivel(toque->getLocation()) - previo) * 0.5f;
        if (ccpDistance(previo, nuevo) < 1.f) return;
        f->trazo.push_back(nuevo);
        redibujarVista();
    }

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
        if (distAntes > 10.f) {
            this->updateZoom(std::clamp(capa->getScale() * distAhora / distAntes, 0.1f, 4.f));
        }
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
        if (f->dibujar && !f->gesto && toque == f->dedo1) terminarTrazo();
        soltar(toque);
    }

    void ccTouchCancelled(CCTouch* toque, CCEvent* evento) {
        auto f = m_fields.self();
        if (toque == f->dedoCopia) { f->dedoCopia = nullptr; return; }
        if (!activo()) return EditorUI::ccTouchCancelled(toque, evento);
        soltar(toque);
    }
};
