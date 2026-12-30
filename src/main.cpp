#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <set>

using namespace geode::prelude;

// ID объектов: заливка, линия контура, градиент, точка
constexpr int FILL = 211, LINE = 468, GLOW = 1011, DOT = 1764;
// Цветовые каналы
constexpr int BLACK = 1010, WHITE = 1011, P1 = 1005, LBG = 1007;

struct Style {
    char const* name;
    int fill;   // цвет заливки (0 = без декора)
    int edge;   // цвет контура
    int glow;   // цвет свечения (0 = нет)
    int inner;  // цвет внутреннего квадрата (0 = нет)
    float innerScale;
    int dots;   // цвет точек по углам (0 = нет)
};

static const Style STYLES[] = {
    {"Простой",  0,     0,     0,  0,     0.f,  0},
    {"Тёмный",   BLACK, WHITE, 0,  0,     0.f,  0},
    {"Неон",     BLACK, P1,    P1, 0,     0.f,  0},
    {"Рамка",    BLACK, WHITE, 0,  WHITE, .33f, 0},
    {"Панель",   LBG,   WHITE, 0,  BLACK, .6f,  0},
    {"Заклёпки", BLACK, WHITE, 0,  0,     0.f,  WHITE},
};

struct Part { int id; float dx, dy, rot, scale; int color, order; };

static float lineOffset() {
    auto line = GameObject::createWithKey(LINE);
    float h = line ? line->getContentSize().height : 2.f;
    return h < 10.f ? 15.f - h / 2.f : 0.f;
}

// sides: true = с этой стороны нет соседа (верх, право, низ, лево)
static std::vector<Part> makeParts(Style const& s, std::array<bool, 4> sides) {
    std::vector<Part> parts;
    if (!s.fill) return parts;
    parts.push_back({FILL, 0, 0, 0, 1, s.fill, 1});
    if (s.glow) parts.push_back({GLOW, 0, 0, 0, 1, s.glow, 2});
    if (s.inner) parts.push_back({FILL, 0, 0, 0, s.innerScale, s.inner, 3});
    if (s.dots) {
        for (float x : {-8.f, 8.f})
            for (float y : {-8.f, 8.f})
                parts.push_back({DOT, x, y, 0, 1, s.dots, 4});
    }
    float o = lineOffset();
    float dx[4] = {0, o, 0, -o};
    float dy[4] = {o, 0, -o, 0};
    for (int i = 0; i < 4; i++) {
        if (sides[i]) parts.push_back({LINE, dx[i], dy[i], 90.f * i, 1, s.edge, 5});
    }
    return parts;
}

static bool isFullBlock(GameObject* obj) {
    if (obj->m_objectType != GameObjectType::Solid) return false;
    auto rect = obj->getObjectRect();
    return std::abs(rect.size.width - 30.f) < 1.f && std::abs(rect.size.height - 30.f) < 1.f;
}

static bool isDecor(GameObject* obj) {
    int id = obj->m_objectID;
    return obj->m_objectType != GameObjectType::Solid &&
        (id == FILL || id == LINE || id == GLOW || id == DOT);
}

struct Data {
    bool block;
    std::vector<std::string> kv;
    std::string get(std::string const& key) const {
        for (size_t i = 0; i + 1 < kv.size(); i += 2)
            if (kv[i] == key) return kv[i + 1];
        return "";
    }
    void set(std::string const& key, std::string const& value) {
        for (size_t i = 0; i + 1 < kv.size(); i += 2) {
            if (kv[i] == key) { kv[i + 1] = value; return; }
        }
        kv.push_back(key);
        kv.push_back(value);
    }
    float num(std::string const& key) const {
        return utils::numFromString<float>(get(key)).unwrapOr(0.f);
    }
};

static std::pair<long, long> cell(float x, float y) {
    return {std::lround(x), std::lround(y)};
}

static void applyStyle(EditorUI* ui, Style const& style) {
    auto editor = ui->m_editorLayer;
    std::vector<Data> objects;
    std::set<std::pair<long, long>> cells;

    for (auto obj : CCArrayExt<GameObject*>(ui->getSelectedObjects())) {
        if (isDecor(obj)) continue; // старый декор заменяется
        std::string str = obj->getSaveString(editor);
        while (!str.empty() && str.back() == ';') str.pop_back();
        Data data{isFullBlock(obj), utils::string::split(str, ",")};
        if (data.block) cells.insert(cell(data.num("2"), data.num("3")));
        objects.push_back(data);
    }
    if (cells.empty()) {
        Notification::create("Выдели обычные блоки", NotificationIcon::Warning)->show();
        return;
    }

    std::string result;
    auto add = [&](std::vector<std::string> const& kv) {
        for (size_t i = 0; i < kv.size(); i++) {
            if (i) result += ",";
            result += kv[i];
        }
        result += ";";
    };

    for (auto& data : objects) {
        if (!data.block) { add(data.kv); continue; }
        float x = data.num("2"), y = data.num("3");
        data.set("1", "1");
        if (style.fill) data.set("24", "3");
        add(data.kv);

        std::array<bool, 4> sides = {
            !cells.count(cell(x, y + 30)), !cells.count(cell(x + 30, y)),
            !cells.count(cell(x, y - 30)), !cells.count(cell(x - 30, y))};

        for (auto const& p : makeParts(style, sides)) {
            Data deco{false, {}};
            deco.set("1", fmt::format("{}", p.id));
            deco.set("2", fmt::format("{}", x + p.dx));
            deco.set("3", fmt::format("{}", y + p.dy));
            deco.set("6", fmt::format("{}", p.rot));
            deco.set("32", fmt::format("{}", p.scale));
            deco.set("21", fmt::format("{}", p.color));
            deco.set("24", "5");
            deco.set("25", fmt::format("{}", p.order));
            // те же группы и слой редактора, что у блока
            for (auto key : {"20", "57"}) {
                auto value = data.get(key);
                if (!value.empty()) deco.set(key, value);
            }
            add(deco.kv);
        }
    }

    ui->onDeleteSelected(nullptr);
    auto created = editor->createObjectsFromString(result, false, false);
    ui->selectObjects(created, true);
    ui->updateButtons();
}

static CCNode* makePreview(Style const& style) {
    auto node = CCNode::create();
    node->setContentSize({40.f, 40.f});
    auto addSprite = [&](int id, float x, float y, float rot, float scale, int color) {
        auto spr = GameObject::createWithKey(id);
        if (!spr) return;
        spr->setPosition({20.f + x, 20.f + y});
        spr->setRotation(rot);
        spr->setScale(scale);
        if (color == BLACK) spr->setColor({0, 0, 0});
        if (color == P1) spr->setColor({0, 255, 120});
        if (color == LBG) spr->setColor({60, 120, 220});
        node->addChild(spr);
    };
    addSprite(1, 0, 0, 0, 1, 0);
    for (auto const& p : makeParts(style, {true, true, true, true}))
        addSprite(p.id, p.dx, p.dy, p.rot, p.scale, p.color);
    return node;
}

class StylePopup : public geode::Popup {
protected:
    EditorUI* m_ui = nullptr;

    bool init(EditorUI* ui) {
        if (!Popup::init(320.f, 230.f)) return false;
        m_ui = ui;
        this->setTitle("Стили блоков");

        for (int i = 0; i < static_cast<int>(std::size(STYLES)); i++) {
            float x = 65.f + (i % 3) * 95.f;
            float y = 150.f - (i / 3) * 90.f;

            auto btn = CCMenuItemSpriteExtra::create(
                makePreview(STYLES[i]), this, menu_selector(StylePopup::onStyle));
            btn->setTag(i);
            btn->setPosition({x, y});
            m_buttonMenu->addChild(btn);

            auto label = CCLabelTTF::create(STYLES[i].name, "Arial", 13.f);
            label->setPosition({x, y - 32.f});
            m_mainLayer->addChild(label);
        }
        return true;
    }

    void onStyle(CCObject* sender) {
        int index = sender->getTag();
        auto ui = m_ui;
        this->onClose(nullptr);
        applyStyle(ui, STYLES[index]);
    }

public:
    static StylePopup* create(EditorUI* ui) {
        auto popup = new StylePopup;
        if (popup->init(ui)) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }
};

class $modify(StyleEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editor) {
        if (!EditorUI::init(editor)) return false;

        auto spr = ButtonSprite::create("Design");
        spr->setScale(.6f);
        auto btn = CCMenuItemSpriteExtra::create(
            spr, this, menu_selector(StyleEditorUI::onStyles));

        auto menu = CCMenu::create();
        menu->setID("design-menu"_spr);
        menu->setPosition({40.f, CCDirector::get()->getWinSize().height / 2 + 30.f});
        menu->addChild(btn);
        this->addChild(menu, 10);
        return true;
    }

    void onStyles(CCObject*) {
        StylePopup::create(this)->show();
    }
};
