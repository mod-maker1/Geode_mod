#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <set>
#include <algorithm>

using namespace geode::prelude;

// ID объектов: заливка, линия контура, точка (GLOW - старый декор "Неона")
constexpr int BLOCK = 207; // Colored Square: сам блок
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

struct Data {
    std::vector<std::string> kv;
    std::string get(std::string const& key) const {
        for (size_t i = 0; i + 1 < kv.size(); i += 2)
            if (kv[i] == key) return kv[i + 1];
        return "";
    }
    void erase(std::string const& key) {
        for (size_t i = 0; i + 1 < kv.size(); i += 2)
            if (kv[i] == key) { kv.erase(kv.begin() + i, kv.begin() + i + 2); return; }
    }
    void set(std::string const& key, std::string const& value) {
        erase(key);
        kv.push_back(key);
        kv.push_back(value);
    }
    float num(std::string const& key) const {
        return utils::numFromString<float>(get(key)).unwrapOr(0.f);
    }
    std::string str() const {
        std::string out;
        for (size_t i = 0; i < kv.size(); i++) out += (i ? "," : "") + kv[i];
        return out + ";";
    }
};

// Шаблон: первый объект это блок, остальные декор; 2 и 3 это смещение от блока
using Template = std::vector<Data>;

static Data makeObject(int id, float x, float y) {
    Data d;
    d.set("1", fmt::format("{}", id));
    d.set("2", fmt::format("{}", x));
    d.set("3", fmt::format("{}", y));
    return d;
}

static Template builtinTemplate(Style const& s, std::array<bool, 4> sides) {
    auto block = makeObject(BLOCK, 0, 0);
    auto color = fmt::format("{}", s.fill ? s.fill : BLACK);
    block.set("21", color);
    if (s.fill) block.set("22", color);
    block.set("24", "1"); // B2
    Template result{block};
    for (auto const& p : makeParts(s, sides)) {
        auto d = makeObject(p.id, p.dx, p.dy);
        d.set("6", fmt::format("{}", p.rot));
        d.set("128", fmt::format("{}", p.sx));
        d.set("129", fmt::format("{}", p.sy));
        d.set("21", fmt::format("{}", p.color));
        d.set("24", "3"); // B1
        d.set("25", fmt::format("{}", p.order));
        d.set("121", "1"); // без столкновений
        result.push_back(d);
    }
    return result;
}

static Template savedTemplate(std::string const& str) {
    Template result;
    for (auto const& part : utils::string::split(str, ";"))
        if (!part.empty()) result.push_back({utils::string::split(part, ",")});
    return result;
}

static std::vector<std::string> getSaves() {
    return Mod::get()->getSavedValue<std::vector<std::string>>("saves");
}

struct Item {
    Data data;
    int id;
    GameObjectType type;
    bool block; // настоящий блок, а не декор
};

static std::vector<Item> readSelection(EditorUI* ui) {
    std::vector<Item> items;
    for (auto obj : CCArrayExt<GameObject*>(ui->getSelectedObjects())) {
        std::string str = obj->getSaveString(ui->m_editorLayer);
        while (!str.empty() && str.back() == ';') str.pop_back();
        Data data{utils::string::split(str, ",")};
        int id = obj->m_objectID;
        auto rect = obj->getObjectRect();
        bool full = obj->m_objectType == GameObjectType::Solid &&
            std::abs(rect.size.width - 30.f) < 1.f && std::abs(rect.size.height - 30.f) < 1.f;
        bool decor = data.get("121") == "1" || (id == FILL && data.get("24") == "5");
        items.push_back({data, id, obj->m_objectType, full && !decor});
    }
    return items;
}

static bool sameCell(Data const& a, Data const& b, float range) {
    return std::abs(a.num("2") - b.num("2")) <= range && std::abs(a.num("3") - b.num("3")) <= range;
}

static void warn(char const* text) {
    Notification::create(text, NotificationIcon::Warning)->show();
}

static void applyTemplate(EditorUI* ui, std::function<Template(std::array<bool, 4>)> make) {
    auto items = readSelection(ui);
    std::vector<Data> blocks;
    std::set<std::pair<long, long>> cells;
    auto cell = [](float x, float y) {
        return std::pair<long, long>{std::lround(x), std::lround(y)};
    };
    for (auto const& item : items) {
        if (item.block && cells.insert(cell(item.data.num("2"), item.data.num("3"))).second)
            blocks.push_back(item.data);
    }
    if (blocks.empty()) return warn("Выдели обычные блоки");

    std::string result;
    for (auto const& item : items) {
        if (item.block) continue;
        bool isDecor = item.type == GameObjectType::Decoration || item.data.get("121") == "1" ||
            item.id == FILL || item.id == LINE || item.id == DOT || item.id == GLOW;
        bool inside = std::any_of(blocks.begin(), blocks.end(),
            [&](Data const& b) { return sameCell(item.data, b, 15.5f); });
        if (!(isDecor && inside)) result += item.data.str(); // остальное не трогаем
    }
    for (auto const& block : blocks) {
        float x = block.num("2"), y = block.num("3");
        std::array<bool, 4> sides = {
            !cells.count(cell(x, y + 30)), !cells.count(cell(x + 30, y)),
            !cells.count(cell(x, y - 30)), !cells.count(cell(x - 30, y))};
        for (auto data : make(sides)) {
            data.set("2", fmt::format("{}", x + data.num("2")));
            data.set("3", fmt::format("{}", y + data.num("3")));
            for (auto key : {"20", "57"}) { // слой и группы блока
                auto value = block.get(key);
                if (!value.empty()) data.set(key, value);
            }
            result += data.str();
        }
    }

    ui->onDeleteSelected(nullptr);
    auto created = ui->m_editorLayer->createObjectsFromString(result, false, false);
    ui->selectObjects(created, true);
    ui->updateButtons();
}

static bool saveSelection(EditorUI* ui) {
    auto items = readSelection(ui);
    auto first = std::find_if(items.begin(), items.end(), [](Item const& i) { return i.block; });
    if (first == items.end()) { warn("Выдели 1 блок с декором"); return false; }
    Data base = first->data;
    for (auto const& i : items) {
        if (i.block && !sameCell(i.data, base, 1.f)) {
            warn("Выдели только один блок с декором");
            return false;
        }
    }
    auto pack = [&](Data d, bool extra, GameObjectType type) {
        d.set("2", fmt::format("{}", d.num("2") - base.num("2")));
        d.set("3", fmt::format("{}", d.num("3") - base.num("3")));
        d.erase("20");
        d.erase("57");
        if (extra && type == GameObjectType::Solid) d.set("121", "1");
        return d.str();
    };
    std::string str = pack(base, false, first->type);
    for (auto it = items.begin(); it != items.end(); ++it)
        if (it != first) str += pack(it->data, true, it->type);
    auto saves = getSaves();
    saves.push_back(str);
    Mod::get()->setSavedValue("saves", saves);
    return true;
}

static CCNode* makePreview(Template objects) {
    auto node = CCNode::create();
    node->setContentSize({40.f, 40.f});
    std::stable_sort(objects.begin(), objects.end(), [](Data const& a, Data const& b) {
        return std::pair(a.num("24"), a.num("25")) < std::pair(b.num("24"), b.num("25"));
    });
    for (auto const& d : objects) {
        auto spr = GameObject::createWithKey(static_cast<int>(d.num("1")));
        if (!spr) continue;
        float scale = d.get("32").empty() ? 1.f : d.num("32");
        spr->setPosition({20.f + d.num("2"), 20.f + d.num("3")});
        spr->setRotation(d.num("6"));
        spr->setScaleX((d.get("128").empty() ? scale : d.num("128")) * (d.get("4") == "1" ? -1 : 1));
        spr->setScaleY((d.get("129").empty() ? scale : d.num("129")) * (d.get("5") == "1" ? -1 : 1));
        int color = static_cast<int>(d.num("21"));
        if (color == BLACK) spr->setColor({0, 0, 0});
        if (color == P1) spr->setColor({0, 255, 120});
        if (color == P2) spr->setColor({0, 200, 255});
        if (color == LBG) spr->setColor({60, 120, 220});
        node->addChild(spr);
    }
    return node;
}

class StylePopup : public geode::Popup {
protected:
    EditorUI* m_ui = nullptr;
    CCLabelBMFont* m_pageLabel = nullptr;
    CCMenuItemSpriteExtra* m_saveBtn = nullptr;
    CCMenuItemSpriteExtra* m_deleteBtn = nullptr;
    ButtonSprite* m_deleteSpr = nullptr;
    std::vector<CCNode*> m_items;
    bool m_deleting = false;
    static inline bool s_saves = false;
    static inline int s_page = 0;

    CCMenuItemSpriteExtra* addButton(CCNode* spr, CCPoint pos, int tag, SEL_MenuHandler handler) {
        auto btn = CCMenuItemSpriteExtra::create(spr, this, handler);
        btn->setTag(tag);
        btn->setPosition(pos);
        m_buttonMenu->addChild(btn);
        return btn;
    }

    static ButtonSprite* text(char const* str) {
        auto spr = ButtonSprite::create(str);
        spr->setScale(.5f);
        return spr;
    }

    bool init(EditorUI* ui) {
        if (!Popup::init(320.f, 250.f)) return false;
        m_ui = ui;
        this->setTitle("Стили блоков");

        // вкладки слева от окна
        addButton(text("Встроенные"), {-42.f, 160.f}, 0, menu_selector(StylePopup::onTab));
        addButton(text("Saves"), {-42.f, 120.f}, 1, menu_selector(StylePopup::onTab));
        addButton(text("<"), {110.f, 22.f}, -1, menu_selector(StylePopup::onPage));
        addButton(text(">"), {210.f, 22.f}, 1, menu_selector(StylePopup::onPage));
        m_saveBtn = addButton(text("+ Save"), {45.f, 22.f}, 0, menu_selector(StylePopup::onSave));
        m_deleteSpr = text("Delete");
        m_deleteBtn = addButton(m_deleteSpr, {275.f, 22.f}, 0, menu_selector(StylePopup::onDelete));

        m_pageLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_pageLabel->setScale(.4f);
        m_pageLabel->setPosition({160.f, 22.f});
        m_mainLayer->addChild(m_pageLabel);
        this->showPage();
        return true;
    }

    void showPage() {
        for (auto node : m_items) node->removeFromParent();
        m_items.clear();
        auto saves = getSaves();
        int count = s_saves ? static_cast<int>(saves.size()) : COUNT;
        int pages = std::max(1, (count + PER_PAGE - 1) / PER_PAGE);
        s_page = std::clamp(s_page, 0, pages - 1);
        m_pageLabel->setString(fmt::format("{}/{}", s_page + 1, pages).c_str());
        m_saveBtn->setVisible(s_saves);
        m_deleteBtn->setVisible(s_saves);
        m_deleteSpr->setColor(m_deleting ? ccColor3B{255, 80, 80} : ccColor3B{255, 255, 255});

        for (int i = s_page * PER_PAGE; i < std::min(count, (s_page + 1) * PER_PAGE); i++) {
            int slot = i % PER_PAGE;
            float x = 65.f + (slot % 3) * 95.f;
            float y = 175.f - (slot / 3) * 85.f;
            auto preview = makePreview(s_saves ? savedTemplate(saves[i])
                : builtinTemplate(STYLES[i], {true, true, true, true}));
            m_items.push_back(addButton(preview, {x, y}, i, menu_selector(StylePopup::onStyle)));

            auto name = s_saves ? fmt::format("Мой {}", i + 1) : std::string(STYLES[i].name);
            auto label = CCLabelTTF::create(name.c_str(), "Arial", 13.f);
            label->setPosition({x, y - 31.f});
            m_mainLayer->addChild(label);
            m_items.push_back(label);
        }
    }

    // перерисовка в следующем кадре, чтобы не удалить нажатую кнопку
    void refresh() {
        Loader::get()->queueInMainThread([self = Ref(this)] { self->showPage(); });
    }

    void onTab(CCObject* sender) {
        s_saves = sender->getTag() == 1;
        s_page = 0;
        m_deleting = false;
        this->refresh();
    }

    void onPage(CCObject* sender) {
        s_page += sender->getTag();
        this->refresh();
    }

    void onSave(CCObject*) {
        if (!saveSelection(m_ui)) return;
        s_page = 999; // открыть последнюю страницу
        this->refresh();
    }

    void onDelete(CCObject*) {
        m_deleting = !m_deleting;
        this->refresh();
    }

    void onStyle(CCObject* sender) {
        int index = sender->getTag();
        auto ui = m_ui;
        auto saves = getSaves();
        if (s_saves) {
            if (index >= static_cast<int>(saves.size())) return;
            if (m_deleting) {
                saves.erase(saves.begin() + index);
                Mod::get()->setSavedValue("saves", saves);
                this->refresh();
                return;
            }
        }
        bool custom = s_saves;
        this->onClose(nullptr);
        if (custom) {
            auto str = saves[index];
            applyTemplate(ui, [str](std::array<bool, 4>) { return savedTemplate(str); });
        } else {
            applyTemplate(ui, [index](std::array<bool, 4> sides) {
                return builtinTemplate(STYLES[index], sides);
            });
        }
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
