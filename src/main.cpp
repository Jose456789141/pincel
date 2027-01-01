#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/ColorPickPopup.hpp>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <vector>

using namespace geode::prelude;
using Reloj = std::chrono::steady_clock;

class $modify(MiEditor, EditorUI) {
    struct Fields {
        bool activo = false;
        bool copiando = false;
        bool gesto = false;
        CCTouch* dedo1 = nullptr;
        CCTouch* dedo2 = nullptr;
        std::vector<CCPoint> trazo;
        CCDrawNode* vista = nullptr;
        ccColor3B color = {255, 255, 255};
        Reloj::time_point ultimoMov;
        CCPoint ultimaPantalla;
    };

    bool init(LevelEditorLayer* capa) {
        if (!EditorUI::init(capa)) return false;

        auto menu = CCMenu::create();
        agregarBoton(menu, "Dibujar", menu_selector(MiEditor::alDibujar));
        agregarBoton(menu, "Color", menu_selector(MiEditor::alColor));
        agregarBoton(menu, "Copiar", menu_selector(MiEditor::alCopiar));
        agregarBoton(menu, "Op -", menu_selector(MiEditor::alBajarOpacidad));
        agregarBoton(menu, "Op +", menu_selector(MiEditor::alSubirOpacidad));
        menu->setLayout(RowLayout::create()->setGap(4.f)->setAutoScale(false));
        menu->setContentSize({360.f, 30.f});
        menu->updateLayout();
        auto pantalla = CCDirector::get()->getWinSize();
        menu->setPosition({pantalla.width / 2, pantalla.height - 60});
        this->addChild(menu, 100);
        return true;
    }

    void agregarBoton(CCMenu* menu, const char* texto, SEL_MenuHandler accion) {
        auto sprite = ButtonSprite::create(texto);
        sprite->setScale(0.5f);
        menu->addChild(CCMenuItemSpriteExtra::create(sprite, this, accion));
    }

    void aviso(std::string const& texto) {
        Notification::create(texto.c_str())->show();
    }

    // ---------- Botones ----------
    void alDibujar(CCObject*) {
        m_fields->activo = !m_fields->activo;
        m_fields->copiando = false;
        reiniciar();
        aviso(m_fields->activo ? "Dibujo activado" : "Dibujo desactivado");
    }

    void alColor(CCObject*) {
        auto popup = ColorPickPopup::create(m_fields->color);
        popup->setCallback([this](ccColor4B const& c) {
            m_fields->color = {c.r, c.g, c.b};
        });
        popup->show();
    }

    void alCopiar(CCObject*) {
        m_fields->copiando = true;
        aviso("Toca un objeto para copiar su color");
    }

    void alBajarOpacidad(CCObject*) { cambiarOpacidad(-0.1f); }
    void alSubirOpacidad(CCObject*) { cambiarOpacidad(0.1f); }

    // ---------- Capas y color ----------
    int capaActual() {
        return std::max(0, static_cast<int>(m_editorLayer->m_currentLayer));
    }

    ColorAction* canal(int id) {
        return m_editorLayer->m_effectManager->getColorAction(id);
    }

    float opacidadCapa(int capa) {
        if (capa > 98) return 1.f;
        auto c = canal(900 + capa);
        if (!c || c->m_fromOpacity <= 0.f) return 1.f;
        return c->m_fromOpacity;
    }

    void cambiarOpacidad(float cambio) {
        int capa = capaActual();
        if (capa > 98) return aviso("Usa una capa entre 0 y 98");
        float nueva = std::clamp(opacidadCapa(capa) + cambio, 0.1f, 1.f);
        int id = 900 + capa;
        auto c = canal(id);
        if (!c) return aviso("No se pudo usar el canal");
        ccColor3B blanco = {255, 255, 255};
        c->m_color = c->m_fromColor = c->m_toColor = blanco;
        c->m_fromOpacity = c->m_toOpacity = c->m_currentOpacity = nueva;

        // Pasa lo blanco de esta capa al canal de la capa
        for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
            if (obj->m_editorLayer != capa) continue;
            if (obj->m_baseColor && obj->m_baseColor->m_colorID == 1011)
                obj->m_baseColor->m_colorID = id;
            if (obj->m_detailColor && obj->m_detailColor->m_colorID == 1011)
                obj->m_detailColor->m_colorID = id;
        }
        aviso(fmt::format("Capa {}: {}%", capa, static_cast<int>(std::round(nueva * 100))));
    }

    // Convierte un color RGB al ajuste HSV sobre blanco
    ccHSVValue aHSV(ccColor3B c) {
        float r = c.r / 255.f, g = c.g / 255.f, b = c.b / 255.f;
        float mx = std::max({r, g, b}), mn = std::min({r, g, b});
        float d = mx - mn, h = 0.f;
        if (d > 0.f) {
            if (mx == r) h = 60.f * std::fmod((g - b) / d, 6.f);
            else if (mx == g) h = 60.f * ((b - r) / d + 2.f);
            else h = 60.f * ((r - g) / d + 4.f);
        }
        if (h > 180.f) h -= 360.f;
        if (h < -180.f) h += 360.f;
        ccHSVValue hsv;
        hsv.h = h;
        hsv.s = mx > 0.f ? d / mx : 0.f;
        hsv.v = mx;
        hsv.absoluteSaturation = true;
        hsv.absoluteBrightness = false;
        return hsv;
    }

    void pintar(GJSpriteColor* parte, int id) {
        if (!parte) return;
        parte->m_colorID = id;
        parte->m_hsv = aHSV(m_fields->color);
        parte->m_usesHSV = true;
    }

    // ---------- Crear objetos ----------
    void punto(CCPoint pos) {
        int tipo = m_selectedObjectIndex > 0 ? m_selectedObjectIndex : 211;
        auto obj = m_editorLayer->createObject(tipo, pos, false);
        if (!obj) return;
        obj->updateCustomScaleX(0.2f);
        obj->updateCustomScaleY(0.2f);
        int capa = capaActual();
        obj->m_editorLayer = capa;
        int id = opacidadCapa(capa) < 1.f ? 900 + capa : 1011;
        pintar(obj->m_baseColor, id);
        pintar(obj->m_detailColor, id);
    }

    void linea(CCPoint a, CCPoint b) {
        int n = std::max(1, static_cast<int>(ccpDistance(a, b) / 5.f));
        for (int i = 1; i <= n; i++) punto(a + (b - a) * (static_cast<float>(i) / n));
    }

    // ---------- Trazo predictivo ----------
    // Si dejas el dedo quieto antes de soltar, corrige a recta o circulo
    void corregirForma() {
        auto& t = m_fields->trazo;
        if (t.size() < 3) return;
        CCPoint a = t.front(), b = t.back();
        float largo = 0.f;
        for (size_t i = 1; i < t.size(); i++) largo += ccpDistance(t[i - 1], t[i]);

        if (ccpDistance(a, b) > largo * 0.9f) {
            t = {a, b};
            return;
        }
        if (ccpDistance(a, b) < largo * 0.2f) {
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
        }
    }

    void terminarTrazo() {
        auto& t = m_fields->trazo;
        if (t.empty()) return;
        auto quieto = std::chrono::duration_cast<std::chrono::milliseconds>(
            Reloj::now() - m_fields->ultimoMov).count();
        if (quieto > 500) corregirForma();
        punto(t.front());
        for (size_t i = 1; i < t.size(); i++) linea(t[i - 1], t[i]);
    }

    void reiniciar() {
        m_fields->trazo.clear();
        if (m_fields->vista) m_fields->vista->clear();
        m_fields->dedo1 = m_fields->dedo2 = nullptr;
        m_fields->gesto = false;
    }

    CCPoint enElNivel(CCPoint pantalla) {
        return m_editorLayer->m_objectLayer->convertToNodeSpace(pantalla);
    }

    void copiarColor(CCPoint pos) {
        GameObject* cercano = nullptr;
        float mejor = 30.f;
        for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
            float d = ccpDistance(obj->getPosition(), pos);
            if (d < mejor) { mejor = d; cercano = obj; }
        }
        if (!cercano) return aviso("No hay ningun objeto ahi");
        m_fields->color = cercano->getColor();
        m_fields->copiando = false;
        aviso("Color copiado");
    }

    // ---------- Dedos ----------
    bool ccTouchBegan(CCTouch* toque, CCEvent* evento) {
        if (m_fields->copiando) {
            copiarColor(enElNivel(toque->getLocation()));
            return false;
        }
        if (!m_fields->activo) return EditorUI::ccTouchBegan(toque, evento);

        if (!m_fields->dedo1 && !m_fields->gesto) {
            m_fields->dedo1 = toque;
            if (!m_fields->vista) {
                m_fields->vista = CCDrawNode::create();
                m_editorLayer->m_objectLayer->addChild(m_fields->vista, 10000);
            }
            m_fields->trazo = {enElNivel(toque->getLocation())};
            m_fields->ultimaPantalla = toque->getLocation();
            m_fields->ultimoMov = Reloj::now();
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
        if (!m_fields->activo) return EditorUI::ccTouchMoved(toque, evento);

        if (m_fields->gesto) {
            if (m_fields->dedo1 && m_fields->dedo2) moverVista(toque);
            return;
        }
        if (toque != m_fields->dedo1 || m_fields->trazo.empty()) return;

        if (ccpDistance(toque->getLocation(), m_fields->ultimaPantalla) > 3.f) {
            m_fields->ultimaPantalla = toque->getLocation();
            m_fields->ultimoMov = Reloj::now();
        }
        // Estabilizador: el trazo sigue al dedo suavemente
        CCPoint previo = m_fields->trazo.back();
        CCPoint nuevo = previo + (enElNivel(toque->getLocation()) - previo) * 0.4f;
        if (ccpDistance(previo, nuevo) < 2.f) return;
        m_fields->trazo.push_back(nuevo);
        m_fields->vista->drawSegment(previo, nuevo, 2.f, ccc4FFromccc3B(m_fields->color));
    }

    // Dos dedos: mover y hacer zoom
    void moverVista(CCTouch* toque) {
        auto d1 = m_fields->dedo1;
        auto d2 = m_fields->dedo2;
        if (toque != d1 && toque != d2) return;
        auto otro = toque == d1 ? d2 : d1;
        CCPoint antes = toque->getPreviousLocation();
        CCPoint ahora = toque->getLocation();
        CCPoint fijo = otro->getLocation();
        CCPoint medioAntes = (antes + fijo) * 0.5f;
        CCPoint medioAhora = (ahora + fijo) * 0.5f;
        float distAntes = ccpDistance(antes, fijo);
        float distAhora = ccpDistance(ahora, fijo);

        auto capa = m_editorLayer->m_objectLayer;
        CCPoint ancla = capa->convertToNodeSpace(medioAntes);
        if (distAntes > 10.f) {
            float zoom = std::clamp(capa->getScale() * distAhora / distAntes, 0.1f, 4.f);
            this->updateZoom(zoom);
        }
        capa->setPosition(capa->getPosition() + medioAhora - capa->convertToWorldSpace(ancla));
    }

    void soltar(CCTouch* toque) {
        if (toque == m_fields->dedo1) m_fields->dedo1 = nullptr;
        else if (toque == m_fields->dedo2) m_fields->dedo2 = nullptr;
        if (!m_fields->dedo1 && !m_fields->dedo2) reiniciar();
    }

    void ccTouchEnded(CCTouch* toque, CCEvent* evento) {
        if (!m_fields->activo) return EditorUI::ccTouchEnded(toque, evento);
        if (!m_fields->gesto && toque == m_fields->dedo1) terminarTrazo();
        soltar(toque);
    }

    void ccTouchCancelled(CCTouch* toque, CCEvent* evento) {
        if (!m_fields->activo) return EditorUI::ccTouchCancelled(toque, evento);
        soltar(toque);
    }
};
