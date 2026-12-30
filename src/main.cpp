#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <set>

using namespace geode::prelude;

// ID объектов: заливка, линия контура, точка (GLOW - старый декор "Неона")
constexpr int FILL = 211, LINE = 468, DOT = 1764, GLOW = 1011;
// Цветовые каналы
constexpr int BLACK = 1010, WHITE = 1011, P1 = 1005, P2 = 1006, LBG = 1007;

enum Pattern { NONE, SQUARE, RING, DIAMOND, DOTS, BUTTON, HSTRIPES, VSTRIPES, CROSS, DIAG, CHECKER };

struct Style {
    char const* name;
    int fill;      // цвет заливки (0 = без декора)
    int edge;      // цвет контура
    Pattern pattern;
    int color;     // цвет узора
    float size;    // размер для квадрата, рамки и ромба
};

static const Style STYLES[] = {
    {"Простой", 0, 0, NONE, 0, 0},
    {"Тёмный", BLACK, WHITE, NONE, 0, 0},
    {"Неон", BLACK, P1, NONE, 0, 0},
    {"Рамка", BLACK, WHITE, SQUARE, WHITE, .33f},
    {"Панель", LBG, WHITE, SQUARE, BLACK, .6f},
    {"Заклёпки", BLACK, WHITE, DOTS, WHITE, 0},
    {"Контур P2", BLACK, P2, NONE, 0, 0},
    {"Белый", WHITE, BLACK, NONE, 0, 0},
    {"Небо", LBG, WHITE, NONE, 0, 0},
    {"Ядро", BLACK, P1, SQUARE, P1, .4f},
    {"Плита", WHITE, BLACK, SQUARE, LBG, .65f},
    {"Окно", BLACK, WHITE, RING, WHITE, .65f},
    {"Портал", BLACK, P2, RING, P2, .55f},
    {"Мишень", WHITE, BLACK, RING, BLACK, .7f},
    {"Ромб", BLACK, WHITE, DIAMOND, WHITE, .45f},
    {"Кристалл", BLACK, P2, DIAMOND, P2, .55f},
    {"Самоцвет", LBG, WHITE, DIAMOND, WHITE, .5f},
    {"Болты", LBG, BLACK, DOTS, BLACK, 0},
    {"Огоньки", BLACK, P1, DOTS, P1, 0},
    {"Кнопка", BLACK, WHITE, BUTTON, WHITE, 0},
    {"Полосы", BLACK, WHITE, HSTRIPES, WHITE, 0},
    {"Лазер", BLACK, P1, HSTRIPES, P1, 0},
    {"Жалюзи", LBG, BLACK, HSTRIPES, BLACK, 0},
    {"Решётка", BLACK, WHITE, VSTRIPES, WHITE, 0},
    {"Штрихкод", WHITE, BLACK, VSTRIPES, BLACK, 0},
    {"Плюс", BLACK, WHITE, CROSS, WHITE, 0},
    {"Прицел", BLACK, P2, CROSS, P2, 0},
    {"Крест", BLACK, P1, DIAG, P1, 0},
    {"Ящик", LBG, BLACK, DIAG, BLACK, 0},
    {"Шахматы", BLACK, WHITE, CHECKER, WHITE, 0},
};
constexpr int COUNT = static_cast<int>(std::size(STYLES));
constexpr int PER_PAGE = 6;

struct Part { int id; float dx, dy, rot, sx, sy; int color, order; };

static float lineOffset() {
    auto line = GameObject::createWithKey(LINE);
    float h = line ? line->getContentSize().height : 2.f;
    return h < 10.f ? 15.f - h / 2.f : 0.f;
}

// sides: true = с этой стороны нет соседа (верх, право, низ, лево)
static std::vector<Part> makeParts(Style const& s, std::array<bool, 4> sides) {
    std::vector<Part> parts;
    if (!s.fill) return parts;
    parts.push_back({FILL, 0, 0, 0, 1, 1, s.fill, 1});

    auto box = [&](float x, float y, float sx, float sy, float rot, int color, int order) {
        parts.push_back({FILL, x, y, rot, sx, sy, color, order});
    };
    int c = s.color;
    switch (s.pattern) {
        case SQUARE: box(0, 0, s.size, s.size, 0, c, 2); break;
        case RING:
            box(0, 0, s.size, s.size, 0, c, 2);
            box(0, 0, s.size - .2f, s.size - .2f, 0, s.fill, 3);
            break;
        case DIAMOND: box(0, 0, s.size, s.size, 45, c, 2); break;
        case DOTS:
            for (float x : {-8.f, 8.f})
                for (float y : {-8.f, 8.f})
                    parts.push_back({DOT, x, y, 0, 1, 1, c, 2});
            break;
        case BUTTON: parts.push_back({DOT, 0, 0, 0, 2.5f, 2.5f, c, 2}); break;
        case HSTRIPES: for (float y : {-7.f, 0.f, 7.f}) box(0, y, .75f, .1f, 0, c, 2); break;
        case VSTRIPES: for (float x : {-7.f, 0.f, 7.f}) box(x, 0, .1f, .75f, 0, c, 2); break;
        case CROSS:
            box(0, 0, .65f, .17f, 0, c, 2);
            box(0, 0, .17f, .65f, 0, c, 2);
            break;
        case DIAG:
            box(0, 0, .95f, .1f, 45, c, 2);
            box(0, 0, .95f, .1f, 135, c, 2);
            break;
        case CHECKER:
            box(-7.5f, 7.5f, .5f, .5f, 0, c, 2);
            box(7.5f, -7.5f, .5f, .5f, 0, c, 2);
            break;
        case NONE: break;
    }

    float o = lineOffset();
    float dx[4] = {0, o, 0, -o};
    float dy[4] = {o, 0, -o, 0};
    for (int i = 0; i < 4; i++) {
        if (sides[i]) parts.push_back({LINE, dx[i], dy[i], 90.f * i, 1, 1, s.edge, 5});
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
            deco.set("128", fmt::format("{}", p.sx));
            deco.set("129", fmt::format("{}", p.sy));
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
    auto addSprite = [&](int id, float x, float y, float rot, float sx, float sy, int color) {
        auto spr = GameObject::createWithKey(id);
        if (!spr) return;
        spr->setPosition({20.f + x, 20.f + y});
        spr->setRotation(rot);
        spr->setScaleX(sx);
        spr->setScaleY(sy);
        if (color == BLACK) spr->setColor({0, 0, 0});
        if (color == P1) spr->setColor({0, 255, 120});
        if (color == P2) spr->setColor({0, 200, 255});
        if (color == LBG) spr->setColor({60, 120, 220});
        node->addChild(spr);
    };
    addSprite(1, 0, 0, 0, 1, 1, 0);
    for (auto const& p : makeParts(style, {true, true, true, true}))
        addSprite(p.id, p.dx, p.dy, p.rot, p.sx, p.sy, p.color);
    return node;
}

class StylePopup : public geode::Popup {
protected:
    EditorUI* m_ui = nullptr;
    CCLabelBMFont* m_pageLabel = nullptr;
    std::vector<CCNode*> m_items;
    static inline int s_page = 0; // помним открытую страницу

    bool init(EditorUI* ui) {
        if (!Popup::init(320.f, 250.f)) return false;
        m_ui = ui;
        this->setTitle("Стили блоков");

        for (int dir : {-1, 1}) {
            auto spr = ButtonSprite::create(dir < 0 ? "<" : ">");
            spr->setScale(.6f);
            auto arrow = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(StylePopup::onPage));
            arrow->setTag(dir);
            arrow->setPosition({160.f + dir * 65.f, 22.f});
            m_buttonMenu->addChild(arrow);
        }
        m_pageLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_pageLabel->setScale(.45f);
        m_pageLabel->setPosition({160.f, 22.f});
        m_mainLayer->addChild(m_pageLabel);

        this->showPage();
        return true;
    }

    void showPage() {
        for (auto node : m_items) node->removeFromParent();
        m_items.clear();
        int pages = (COUNT + PER_PAGE - 1) / PER_PAGE;
        m_pageLabel->setString(fmt::format("{}/{}", s_page + 1, pages).c_str());

        for (int i = s_page * PER_PAGE; i < std::min(COUNT, (s_page + 1) * PER_PAGE); i++) {
            int slot = i % PER_PAGE;
            float x = 65.f + (slot % 3) * 95.f;
            float y = 175.f - (slot / 3) * 85.f;

            auto btn = CCMenuItemSpriteExtra::create(
                makePreview(STYLES[i]), this, menu_selector(StylePopup::onStyle));
            btn->setTag(i);
            btn->setPosition({x, y});
            m_buttonMenu->addChild(btn);
            m_items.push_back(btn);

            auto label = CCLabelTTF::create(STYLES[i].name, "Arial", 13.f);
            label->setPosition({x, y - 31.f});
            m_mainLayer->addChild(label);
            m_items.push_back(label);
        }
    }

    void onPage(CCObject* sender) {
        int pages = (COUNT + PER_PAGE - 1) / PER_PAGE;
        s_page = (s_page + sender->getTag() + pages) % pages;
        this->showPage();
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
