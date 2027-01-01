#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/ColorPickPopup.hpp>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <utility>
#include <vector>

using namespace geode::prelude;
using Reloj = std::chrono::steady_clock;

class $modify(MiEditor, EditorUI) {
    struct Fields {
        bool dibujar = false, borrar = false, copiando = false;
        bool gesto = false, corregido = false, barraOculta = false;
        CCTouch* dedo1 = nullptr;
        CCTouch* dedo2 = nullptr;
        CCTouch* dedoCopia = nullptr;
        std::vector<CCPoint> trazo;
        std::vector<std::pair<Ref<CCNode>, float>> movidos;
        CCDrawNode* vista = nullptr;
        CCMenu* panel = nullptr;
        CCSprite* muestra = nullptr;
        Slider* barra = nullptr;
        CCLabelBMFont* textoTam = nullptr;
        ccColor3B color = {255, 255, 255};
        float tam = 0.2f;
        Reloj::time_point ultimoMov;
        CCPoint ancla;
    };

    // ---------- Interfaz ----------
    bool init(LevelEditorLayer* capa) {
        if (!EditorUI::init(capa)) return false;
        auto win = CCDirector::get()->getWinSize();

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        auto abrir = boton(menu, "Pincel", menu_selector(MiEditor::alAbrir));
        abrir->setPosition({win.width / 2, win.height - 60});
        this->addChild(menu, 100);

        auto panel = CCMenu::create();
        panel->setPosition({0, 0});
        float x = win.width - 55, y = win.height / 2 + 70;
        boton(panel, "Dibujar", menu_selector(MiEditor::alDibujar))->setPosition({x, y});
        boton(panel, "Borrar", menu_selector(MiEditor::alBorrar))->setPosition({x, y - 28});
        boton(panel, "Copiar", menu_selector(MiEditor::alCopiar))->setPosition({x, y - 56});
        boton(panel, "Op -", menu_selector(MiEditor::alBajarOpacidad))->setPosition({x, y - 84});
        boton(panel, "Op +", menu_selector(MiEditor::alSubirOpacidad))->setPosition({x, y - 112});

        auto muestra = CCSprite::createWithSpriteFrameName("GJ_colorBtn_001.png");
        muestra->setScale(0.6f);
        auto colorBtn = CCMenuItemSpriteExtra::create(muestra, this, menu_selector(MiEditor::alColor));
        colorBtn->setPosition({x, y - 142});
        panel->addChild(colorBtn);
        panel->setVisible(false);
        this->addChild(panel, 100);
        m_fields->panel = panel;
        m_fields->muestra = muestra;

        auto barra = Slider::create(this, menu_selector(MiEditor::alTamano), 0.6f);
        barra->setRotation(-90.f);
        barra->setPosition({60.f, win.height / 2 + 20});
        barra->setValue((m_fields->tam - 0.05f) / 0.95f);
        barra->setVisible(false);
        this->addChild(barra, 100);
        m_fields->barra = barra;

        auto texto = CCLabelBMFont::create("", "bigFont.fnt");
        texto->setScale(0.35f);
        texto->setPosition({60.f, win.height / 2 - 55});
        texto->setVisible(false);
        this->addChild(texto, 100);
        m_fields->textoTam = texto;
        ponerTextoTam();

        this->schedule(schedule_selector(MiEditor::revisarQuieto), 0.05f);
        return true;
    }

    CCMenuItemSpriteExtra* boton(CCMenu* menu, const char* texto, SEL_MenuHandler accion) {
        auto sprite = ButtonSprite::create(texto);
        sprite->setScale(0.5f);
        auto item = CCMenuItemSpriteExtra::create(sprite, this, accion);
        menu->addChild(item);
        return item;
    }

    void aviso(std::string const& texto) {
        Notification::create(texto.c_str())->show();
    }

    void ponerTextoTam() {
        auto t = fmt::format("{}", static_cast<int>(std::round(m_fields->tam * 100)));
        m_fields->textoTam->setString(t.c_str());
    }

    void actualizarModo() {
        bool activo = m_fields->dibujar || m_fields->borrar;
        m_fields->barra->setVisible(activo);
        m_fields->textoTam->setVisible(activo);
        moverBarra(activo);
        reiniciar();
    }

    // Baja la barra de objetos y la vuelve a subir
    void moverBarra(bool ocultar) {
        if (ocultar == m_fields->barraOculta) return;
        m_fields->barraOculta = ocultar;
        if (!ocultar) {
            for (auto& par : m_fields->movidos) par.first->setPositionY(par.second);
            m_fields->movidos.clear();
            return;
        }
        std::vector<CCNode*> nodos = {m_tabsMenu, m_editButtonBar, m_deleteMenu};
        for (auto id : {"background-sprite", "spacer-line-left", "spacer-line-right",
                        "toolbar-categories-menu", "toolbar-toggles-menu"}) {
            nodos.push_back(this->getChildByID(id));
        }
        if (m_createButtonBars) {
            for (auto nodo : CCArrayExt<CCNode*>(m_createButtonBars)) nodos.push_back(nodo);
        }
        for (auto nodo : nodos) {
            if (!nodo) continue;
            m_fields->movidos.push_back({nodo, nodo->getPositionY()});
            nodo->setPositionY(nodo->getPositionY() - 300.f);
        }
    }

    // ---------- Botones ----------
    void alAbrir(CCObject*) {
        m_fields->panel->setVisible(!m_fields->panel->isVisible());
    }

    void alDibujar(CCObject*) {
        m_fields->dibujar = !m_fields->dibujar;
        m_fields->borrar = m_fields->copiando = false;
        actualizarModo();
        aviso(m_fields->dibujar ? "Modo dibujo" : "Dibujo apagado");
    }

    void alBorrar(CCObject*) {
        m_fields->borrar = !m_fields->borrar;
        m_fields->dibujar = m_fields->copiando = false;
        actualizarModo();
        aviso(m_fields->borrar ? "Modo borrador" : "Borrador apagado");
    }

    void alCopiar(CCObject*) {
        m_fields->copiando = true;
        aviso("Toca un objeto para copiar su color");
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

    void alTamano(CCObject* sender) {
        float v = static_cast<SliderThumb*>(sender)->getValue();
        m_fields->tam = 0.05f + v * 0.95f;
        ponerTextoTam();
    }

    void alBajarOpacidad(CCObject*) { cambiarOpacidad(-0.1f); }
    void alSubirOpacidad(CCObject*) { cambiarOpacidad(0.1f); }

    // ---------- Capas y opacidad ----------
    int capaActual() {
        return std::clamp(static_cast<int>(m_editorLayer->m_currentLayer), 0, 98);
    }

    float opacidadCapa(int capa) {
        auto c = m_editorLayer->m_effectManager->getColorAction(900 + capa);
        if (!c || c->m_fromOpacity <= 0.f) return 1.f;
        return std::min(c->m_fromOpacity, 1.f);
    }

    // Cada capa tiene su canal blanco: ahi vive la opacidad
    void prepararCanal(int capa, float opacidad) {
        auto manager = m_editorLayer->m_effectManager;
        auto c = manager->getColorAction(900 + capa);
        if (!c) return;
        ccColor3B blanco = {255, 255, 255};
        c->m_color = c->m_fromColor = c->m_toColor = blanco;
        c->m_fromOpacity = c->m_toOpacity = c->m_currentOpacity = opacidad;
        c->m_duration = 0.f;
        manager->colorActionChanged(c);
        m_editorLayer->m_updateColorSprites = true;
    }

    void cambiarOpacidad(float cambio) {
        int capa = capaActual();
        float nueva = std::clamp(opacidadCapa(capa) + cambio, 0.1f, 1.f);
        prepararCanal(capa, nueva);
        aviso(fmt::format("Capa {}: {}%", capa, static_cast<int>(std::round(nueva * 100))));
    }

    // ---------- Color ----------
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
        auto f = [&](float n) {
            float k = std::fmod(n + h / 60.f, 6.f);
            float val = v - v * s * std::max(0.f, std::min({k, 4.f - k, 1.f}));
            return static_cast<GLubyte>(std::round(val * 255.f));
        };
        return {f(5.f), f(3.f), f(1.f)};
    }

    // Lee el color desde el canal y el ajuste HSV del objeto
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

    // ---------- Dibujar y borrar ----------
    void pintar(GJSpriteColor* parte, int id) {
        if (!parte) return;
        auto hsv = rgbAHSV(m_fields->color);
        if (hsv.h > 180.f) hsv.h -= 360.f;
        if (hsv.h < -180.f) hsv.h += 360.f;
        parte->m_colorID = id;
        parte->m_hsv = hsv;
        parte->m_usesHSV = true;
    }

    void punto(CCPoint pos) {
        int tipo = m_selectedObjectIndex > 0 ? m_selectedObjectIndex : 211;
        auto obj = m_editorLayer->createObject(tipo, pos, false);
        if (!obj) return;
        obj->updateCustomScaleX(m_fields->tam);
        obj->updateCustomScaleY(m_fields->tam);
        int capa = capaActual();
        obj->m_editorLayer = capa;
        pintar(obj->m_baseColor, 900 + capa);
        pintar(obj->m_detailColor, 900 + capa);
    }

    void borrarEn(CCPoint pos) {
        float radio = std::max(8.f, m_fields->tam * 30.f);
        int capa = m_editorLayer->m_currentLayer;
        std::vector<GameObject*> lista;
        for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
            if (capa >= 0 && obj->m_editorLayer != capa) continue;
            if (ccpDistance(obj->getPosition(), pos) <= radio) lista.push_back(obj);
        }
        for (auto obj : lista) m_editorLayer->removeObject(obj, false);
    }

    // ---------- Trazo predictivo ----------
    void revisarQuieto(float) {
        if (!m_fields->dibujar || !m_fields->dedo1 || m_fields->gesto) return;
        if (m_fields->corregido || m_fields->trazo.size() < 3) return;
        auto quieto = std::chrono::duration_cast<std::chrono::milliseconds>(
            Reloj::now() - m_fields->ultimoMov).count();
        if (quieto < 450) return;
        corregirForma();
        m_fields->corregido = true;
        redibujarVista();
    }

    void corregirForma() {
        auto& t = m_fields->trazo;
        CCPoint a = t.front(), b = t.back();
        float largo = 0.f;
        for (size_t i = 1; i < t.size(); i++) largo += ccpDistance(t[i - 1], t[i]);

        if (ccpDistance(a, b) > largo * 0.88f) {
            t = {a, b};
            aviso("Recta");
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
            aviso("Circulo");
        } else {
            for (int vuelta = 0; vuelta < 8; vuelta++) {
                for (size_t i = 1; i + 1 < t.size(); i++) {
                    t[i] = (t[i - 1] + t[i] * 2.f + t[i + 1]) * 0.25f;
                }
            }
            aviso("Curva suavizada");
        }
    }

    void redibujarVista() {
        auto& t = m_fields->trazo;
        m_fields->vista->clear();
        for (size_t i = 1; i < t.size(); i++) {
            m_fields->vista->drawSegment(t[i - 1], t[i], 15.f * m_fields->tam, ccc4FFromccc3B(m_fields->color));
        }
    }

    void terminarTrazo() {
        auto& t = m_fields->trazo;
        if (t.empty()) return;
        int capa = capaActual();
        float opacidad = opacidadCapa(capa);
        prepararCanal(capa, opacidad);
        // Con transparencia se separan mas los puntos para que no se encimen
        float diametro = 30.f * m_fields->tam;
        float paso = std::max(1.5f, diametro * (opacidad < 1.f ? 0.9f : 0.5f));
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

    // ---------- Dedos ----------
    void reiniciar() {
        m_fields->trazo.clear();
        if (m_fields->vista) m_fields->vista->clear();
        m_fields->dedo1 = m_fields->dedo2 = nullptr;
        m_fields->gesto = m_fields->corregido = false;
    }

    CCPoint enElNivel(CCPoint pantalla) {
        return m_editorLayer->m_objectLayer->convertToNodeSpace(pantalla);
    }

    bool ccTouchBegan(CCTouch* toque, CCEvent* evento) {
        if (m_fields->copiando) {
            m_fields->dedoCopia = toque;
            copiarColor(enElNivel(toque->getLocation()));
            return true;
        }
        if (!m_fields->dibujar && !m_fields->borrar) return EditorUI::ccTouchBegan(toque, evento);

        if (!m_fields->dedo1 && !m_fields->gesto) {
            m_fields->dedo1 = toque;
            m_fields->ancla = toque->getLocation();
            m_fields->ultimoMov = Reloj::now();
            CCPoint pos = enElNivel(toque->getLocation());
            if (m_fields->borrar) {
                this->deselectAll();
                borrarEn(pos);
                return true;
            }
            if (!m_fields->vista) {
                m_fields->vista = CCDrawNode::create();
                m_editorLayer->m_objectLayer->addChild(m_fields->vista, 10000);
            }
            m_fields->trazo = {pos};
            return true;
        }
        if (m_fields->dedo1 && !m_fields->dedo2) {
            m_fields->dedo2 = toque;
            m_fields->gesto = true;
            m_fields->trazo.clear();
            if (m_fields->vista) m_fields->vista->clear();
            return true;
        }
        return false;
    }

    void ccTouchMoved(CCTouch* toque, CCEvent* evento) {
        if (toque == m_fields->dedoCopia) return;
        if (!m_fields->dibujar && !m_fields->borrar) return EditorUI::ccTouchMoved(toque, evento);

        if (m_fields->gesto) {
            if (m_fields->dedo1 && m_fields->dedo2) moverVista(toque);
            return;
        }
        if (toque != m_fields->dedo1) return;
        if (m_fields->borrar) return borrarEn(enElNivel(toque->getLocation()));
        if (m_fields->corregido || m_fields->trazo.empty()) return;

        // Un temblor chico del dedo no cuenta como movimiento
        if (ccpDistance(toque->getLocation(), m_fields->ancla) > 8.f) {
            m_fields->ancla = toque->getLocation();
            m_fields->ultimoMov = Reloj::now();
        }
        CCPoint previo = m_fields->trazo.back();
        CCPoint nuevo = previo + (enElNivel(toque->getLocation()) - previo) * 0.5f;
        if (ccpDistance(previo, nuevo) < 1.f) return;
        m_fields->trazo.push_back(nuevo);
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
        if (toque == m_fields->dedo1) m_fields->dedo1 = nullptr;
        else if (toque == m_fields->dedo2) m_fields->dedo2 = nullptr;
        if (!m_fields->dedo1 && !m_fields->dedo2) reiniciar();
    }

    void ccTouchEnded(CCTouch* toque, CCEvent* evento) {
        if (toque == m_fields->dedoCopia) { m_fields->dedoCopia = nullptr; return; }
        if (!m_fields->dibujar && !m_fields->borrar) return EditorUI::ccTouchEnded(toque, evento);
        if (m_fields->dibujar && !m_fields->gesto && toque == m_fields->dedo1) terminarTrazo();
        soltar(toque);
    }

    void ccTouchCancelled(CCTouch* toque, CCEvent* evento) {
        if (toque == m_fields->dedoCopia) { m_fields->dedoCopia = nullptr; return; }
        if (!m_fields->dibujar && !m_fields->borrar) return EditorUI::ccTouchCancelled(toque, evento);
        soltar(toque);
    }
};
