#include "mainwindow.hpp"

#include "CameraCommand.hpp"
#include "DrawManager.hpp"
#include "ObjectCommand.hpp"
#include "QtDrawerFactory.hpp"
#include "SceneCommand.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QFrame>
#include <QGraphicsView>
#include <QLabel>
#include <QListWidget>
#include <QMouseEvent>
#include <QPainterPath>
#include <QSpinBox>
#include <QStyleOptionSpinBox>
#include <QIcon>
#include <QPen>
#include <QPainter>
#include <QPalette>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QTabWidget>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>

namespace
{
const std::array<QString, 4> names{"Куб", "Параллелепипед", "Пирамида", "Призма"};
constexpr std::array<double, 3> roughnessPresets{1.0, 0.48, 0.16};
const std::array<Spectrum, 4> primitiveColors{
    Spectrum{0.31, 0.77, 0.73}, Spectrum{0.45, 0.62, 0.93},
    Spectrum{0.96, 0.60, 0.34}, Spectrum{0.70, 0.57, 0.95}};

const QString windowStyle = QStringLiteral(R"(
QMainWindow, QWidget#central { background: #111820; color: #e8edf3; }
QWidget { color: #e8edf3; font-size: 13px; }
QFrame#header { background: #161f29; border-bottom: 1px solid #2b3946; }
QFrame#panel { background: #18222d; border: 1px solid #2b3946; border-radius: 12px; }
QFrame#viewportShell { background: #101923; border: 1px solid #2b3946; border-radius: 12px; }
QLabel#title { font-size: 24px; font-weight: 700; }
QLabel#heading { font-size: 15px; font-weight: 700; }
QLabel#section { color: #a8cbcc; font-size: 12px; font-weight: 700; }
QLabel#muted { color: #a4b6c7; }
QLabel#notice { color: #fab78d; }
QLabel#mark { color: #10221f; background: #8bdfcd; border-radius: 10px; font-weight: 800; font-size: 17px; }
QPushButton {
    background: #243341; color: #edf3f8; border: 1px solid #364959;
    border-radius: 7px; padding: 7px 9px; min-height: 19px;
}
QPushButton:hover { background: #304756; border-color: #6d9d9e; }
QPushButton:focus, QComboBox:focus, QAbstractSpinBox:focus, QListWidget:focus { border: 1px solid #8bdfcd; }
QPushButton:disabled { color: #788a9d; background: #1d2834; border-color: #2b3946; }
QPushButton#primary { background: #8bdfcd; color: #10231f; font-weight: 700; border-color: #8bdfcd; }
QPushButton#primary:hover { background: #abecdf; }
QPushButton#primary:disabled { background: #243341; color: #809bad; border-color: #364959; }
QPushButton#library { text-align: left; padding: 8px 10px; }
QListWidget { background: #121c26; border: 1px solid #2b3946; border-radius: 7px; padding: 4px; outline: 0; }
QListWidget::item { min-height: 24px; padding: 5px; border-radius: 4px; }
QListWidget::item:selected { background: #315358; color: #f0fffc; }
QTabWidget::pane { border: 0; border-top: 1px solid #334552; }
QTabBar::tab { padding: 9px 11px; color: #aebfcf; border-bottom: 2px solid transparent; }
QTabBar::tab:selected { color: #a5eadb; border-bottom: 2px solid #8bdfcd; }
QAbstractSpinBox, QComboBox {
    background: #111c26; border: 1px solid #35495b; border-radius: 5px;
    padding: 4px; min-height: 20px; selection-background-color: #315358;
}
QAbstractSpinBox::up-button, QAbstractSpinBox::down-button {
    subcontrol-origin: border; width: 16px; height: 13px;
    background: #223341; border: 0;
}
QAbstractSpinBox::up-button { subcontrol-position: top right; margin: 1px 1px 0 0; border-top-right-radius: 4px; }
QAbstractSpinBox::down-button { subcontrol-position: bottom right; margin: 0 1px 1px 0; border-bottom-right-radius: 4px; }
QAbstractSpinBox::up-button:hover, QAbstractSpinBox::down-button:hover { background: #365466; }
QAbstractSpinBox::up-arrow, QAbstractSpinBox::down-arrow { image: none; }
QComboBox QAbstractItemView { color: #e8edf3; background: #18222d; selection-background-color: #315358; }
QScrollArea { background: transparent; border: 0; }
QScrollBar:vertical { width: 8px; background: transparent; }
QScrollBar::handle:vertical { border-radius: 3px; background: #41586b; min-height: 24px; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QCheckBox { spacing: 7px; }
QCheckBox::indicator { width: 14px; height: 14px; border: 1px solid #587584; border-radius: 3px; background: #13202b; }
QCheckBox::indicator:checked { border-color: #b2f2e5; background: #77cbbd; }
QToolTip { background: #243341; color: #ffffff; border: 1px solid #597383; }
)");

class SceneView final : public QGraphicsView
{
public:
    explicit SceneView(QWidget *parent) : QGraphicsView(parent)
    {
        setFrameShape(QFrame::NoFrame);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setAlignment(Qt::AlignLeft | Qt::AlignTop);
        setRenderHint(QPainter::Antialiasing, true);
    }

protected:
    void drawBackground(QPainter *painter, const QRectF &rect) override
    {
        QRadialGradient gradient(sceneRect().center(), std::max(sceneRect().width(), sceneRect().height()) * 0.62);
        gradient.setColorAt(0, QColor("#223642"));
        gradient.setColorAt(1, QColor("#101923"));
        painter->fillRect(rect, gradient);
        painter->setPen(QPen(QColor(133, 175, 192, 64), 1));
        const auto center = sceneRect().center();
        constexpr int step = 24;
        for (double y = center.y() + std::floor((rect.top() - center.y()) / step) * step;
             y <= rect.bottom(); y += step)
            for (double x = center.x() + std::floor((rect.left() - center.x()) / step) * step;
                 x <= rect.right(); x += step)
                painter->drawPoint(QPointF(x, y));
    }
};

QLabel *label(const QString &text, QWidget *parent, const char *role = nullptr)
{
    auto widget = new QLabel(text, parent);
    if (role)
        widget->setObjectName(role);
    return widget;
}

void section(QVBoxLayout *layout, const QString &text)
{
    layout->addSpacing(6);
    layout->addWidget(label(text, layout->parentWidget(), "section"));
}

template<class SpinBox>
class ArrowSpinBox final : public SpinBox
{
public:
    using SpinBox::SpinBox;

protected:
    void paintEvent(QPaintEvent *event) override
    {
        SpinBox::paintEvent(event);
        QStyleOptionSpinBox option;
        this->initStyleOption(&option);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const auto drawArrow = [&](QStyle::SubControl button, QAbstractSpinBox::StepEnabledFlag step,
                                   double direction) {
            const QRect rect = this->style()->subControlRect(QStyle::CC_SpinBox, &option, button, this);
            const QPointF center = QRectF(rect).center();
            const auto ink = this->isEnabled() && option.stepEnabled.testFlag(step)
                ? QColor("#d8eaf2") : QColor("#6b8291");
            painter.setPen(QPen(ink, 1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            QPainterPath arrow;
            arrow.moveTo(center + QPointF(-2.8, 1.3 * direction));
            arrow.lineTo(center + QPointF(0, -1.3 * direction));
            arrow.lineTo(center + QPointF(2.8, 1.3 * direction));
            painter.drawPath(arrow);
        };
        drawArrow(QStyle::SC_SpinBoxUp, QAbstractSpinBox::StepUpEnabled, 1);
        drawArrow(QStyle::SC_SpinBoxDown, QAbstractSpinBox::StepDownEnabled, -1);
    }
};

QDoubleSpinBox *number(QWidget *parent, double minimum, double maximum, double step, int decimals)
{
    auto spin = new ArrowSpinBox<QDoubleSpinBox>(parent);
    spin->setRange(minimum, maximum);
    spin->setDecimals(decimals);
    spin->setSingleStep(step);
    spin->setKeyboardTracking(false);
    return spin;
}

QWidget *field(QVBoxLayout *layout, const QString &title, QWidget *control, QLabel **caption = nullptr)
{
    auto row = new QWidget(layout->parentWidget());
    auto rowLayout = new QHBoxLayout(row);
    rowLayout->setContentsMargins(0, 0, 0, 0);
    auto text = label(title, row, "muted");
    text->setBuddy(control);
    rowLayout->addWidget(text, 1);
    rowLayout->addWidget(control, 1);
    layout->addWidget(row);
    if (caption)
        *caption = text;
    return row;
}

using Fields = std::array<QDoubleSpinBox *, 3>;

QWidget *vectorField(QVBoxLayout *layout, const QString &title, const QStringList &axes,
                     Fields &fields, double minimum, double maximum, double step, int decimals)
{
    auto row = new QWidget(layout->parentWidget());
    auto vertical = new QVBoxLayout(row);
    vertical->setContentsMargins(0, 0, 0, 0);
    vertical->setSpacing(4);
    vertical->addWidget(label(title, row, "muted"));
    auto horizontal = new QHBoxLayout();
    horizontal->setSpacing(6);
    for (int i = 0; i < 3; ++i)
    {
        auto input = number(row, minimum, maximum, step, decimals);
        input->setPrefix(axes[i] + " ");
        input->setAccessibleName(title + " " + axes[i]);
        input->setMinimumWidth(65);
        horizontal->addWidget(input, 1);
        fields[i] = input;
    }
    vertical->addLayout(horizontal);
    layout->addWidget(row);
    return row;
}

Vertex vectorValue(const Fields &inputs)
{
    return Vertex(inputs[0]->value(), inputs[1]->value(), inputs[2]->value());
}

void showVector(const Fields &inputs, const Vertex &v)
{
    inputs[0]->setValue(v.X());
    inputs[1]->setValue(v.Y());
    inputs[2]->setValue(v.Z());
}

Spectrum spectrumValue(const Fields &inputs)
{
    return {inputs[0]->value() / 255, inputs[1]->value() / 255, inputs[2]->value() / 255};
}

void showSpectrum(const Fields &inputs, const Spectrum &s)
{
    for (size_t i = 0; i < inputs.size(); ++i)
        inputs[i]->setValue(std::round(s[i] * 255));
}

QWidget *scrollPanel(QWidget *contents)
{
    auto scroll = new QScrollArea();
    contents->setAutoFillBackground(false);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidget(contents);
    scroll->viewport()->setAutoFillBackground(false);
    scroll->setStyleSheet("QWidget#tabContents { background: #18222d; }");
    contents->setObjectName("tabContents");
    return scroll;
}

QIcon shapeIcon(PrimitiveKind kind, const Spectrum &color)
{
    QPixmap icon(64, 64);
    icon.setDevicePixelRatio(2);
    icon.fill(Qt::transparent);
    QPainter painter(&icon);
    painter.setRenderHint(QPainter::Antialiasing);
    const QColor ink = QColor::fromRgbF(color[0], color[1], color[2]);
    painter.setPen(QPen(ink, 1.25, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    auto polygon = [&](std::initializer_list<QPointF> vertices, int opacity) {
        auto fill = ink;
        fill.setAlpha(opacity);
        painter.setBrush(fill);
        QPolygonF shape;
        for (const auto &point : vertices)
            shape << point;
        painter.drawPolygon(shape);
    };

    switch (kind)
    {
    case PrimitiveKind::Cube:
        polygon({{5, 10}, {15, 5}, {26, 10}, {16, 15}}, 88);
        polygon({{5, 10}, {16, 15}, {16, 27}, {5, 22}}, 35);
        polygon({{16, 15}, {26, 10}, {26, 22}, {16, 27}}, 65);
        break;
    case PrimitiveKind::Box:
        polygon({{3, 13}, {13, 7}, {29, 11}, {19, 17}}, 88);
        polygon({{3, 13}, {19, 17}, {19, 25}, {3, 21}}, 35);
        polygon({{19, 17}, {29, 11}, {29, 19}, {19, 25}}, 65);
        break;
    case PrimitiveKind::Pyramid:
        polygon({{4, 21}, {16, 5}, {19, 27}}, 50);
        polygon({{19, 27}, {16, 5}, {28, 20}}, 88);
        break;
    case PrimitiveKind::Prism:
        polygon({{8, 8}, {16, 5}, {25, 8}, {27, 12}, {18, 16}, {9, 13}}, 88);
        polygon({{9, 13}, {18, 16}, {15, 27}, {6, 24}}, 35);
        polygon({{18, 16}, {27, 12}, {24, 23}, {15, 27}}, 65);
        break;
    }
    return QIcon(icon);
}
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    buildInterface();
    m_facade.execute(std::make_shared<InitSceneCommand>());
    m_facade.execute(std::make_shared<ClearSceneCommand>());
    updateList(-1);
}

MainWindow::~MainWindow()
{
    ManagerSolution::getManager<DrawManager>()->setDrawer(nullptr);
}

void MainWindow::buildInterface()
{
    setWindowTitle("Конструктор 3D");
    setMinimumSize(920, 620);
    resize(1240, 760);
    auto darkPalette = palette();
    darkPalette.setColor(QPalette::Window, QColor("#18222d"));
    darkPalette.setColor(QPalette::Base, QColor("#111c26"));
    darkPalette.setColor(QPalette::Button, QColor("#243341"));
    darkPalette.setColor(QPalette::Text, QColor("#e8edf3"));
    darkPalette.setColor(QPalette::ButtonText, QColor("#e8edf3"));
    darkPalette.setColor(QPalette::WindowText, QColor("#e8edf3"));
    setPalette(darkPalette);
    setStyleSheet(windowStyle);

    auto central = new QWidget(this);
    central->setObjectName("central");
    auto root = new QVBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    setCentralWidget(central);

    auto header = new QFrame(central);
    header->setObjectName("header");
    auto bar = new QHBoxLayout(header);
    bar->setContentsMargins(24, 13, 24, 13);
    bar->setSpacing(12);
    auto mark = label("3D", header, "mark");
    mark->setAlignment(Qt::AlignCenter);
    mark->setFixedSize(43, 40);
    bar->addWidget(mark);
    bar->addWidget(label("Конструктор композиций", header, "title"));
    bar->addStretch();
    auto clear = new QPushButton("Очистить сцену", header);
    clear->setObjectName("clearScene");
    bar->addWidget(clear);
    root->addWidget(header);

    auto workspace = new QHBoxLayout();
    workspace->setContentsMargins(18, 17, 18, 10);
    workspace->setSpacing(14);
    root->addLayout(workspace, 1);

    auto left = new QFrame(central);
    left->setObjectName("panel");
    left->setFixedWidth(207);
    auto leftLayout = new QVBoxLayout(left);
    leftLayout->setContentsMargins(13, 13, 13, 13);
    leftLayout->setSpacing(7);
    leftLayout->addWidget(label("Библиотека фигур", left, "heading"));
    for (size_t i = 0; i < names.size(); ++i)
    {
        const auto kind = static_cast<PrimitiveKind>(i);
        auto button = new QPushButton(shapeIcon(kind, primitiveColors[i]), names[i], left);
        button->setIconSize(QSize(26, 26));
        button->setObjectName("library");
        button->setProperty("primitiveKind", static_cast<int>(i));
        leftLayout->addWidget(button);
        m_library[i] = button;
        connect(button, &QPushButton::clicked, this, [this, kind] { addPrimitive(kind); });
    }

    leftLayout->addSpacing(15);
    auto listHeading = new QHBoxLayout();
    listHeading->addWidget(label("Фигуры на сцене", left, "heading"), 1);
    m_count = label({}, left, "muted");
    listHeading->addWidget(m_count);
    leftLayout->addLayout(listHeading);
    m_objects = new QListWidget(left);
    m_objects->setObjectName("objects");
    m_objects->setAccessibleName("Фигуры на сцене");
    leftLayout->addWidget(m_objects, 1);
    m_remove = new QPushButton("Удалить фигуру", left);
    m_remove->setObjectName("remove");
    leftLayout->addWidget(m_remove);
    workspace->addWidget(left);

    auto center = new QFrame(central);
    center->setObjectName("viewportShell");
    auto centerLayout = new QVBoxLayout(center);
    centerLayout->setContentsMargins(1, 5, 1, 7);
    centerLayout->setSpacing(0);
    auto viewHeader = new QHBoxLayout();
    viewHeader->setContentsMargins(15, 2, 12, 6);
    viewHeader->addWidget(label("Вид с камеры", center, "heading"), 1);
    auto wireframe = new QCheckBox("Каркас", center);
    wireframe->setObjectName("wireframe");
    viewHeader->addWidget(wireframe);
    centerLayout->addLayout(viewHeader);
    m_view = new SceneView(center);
    m_view->setObjectName("sceneView");
    centerLayout->addWidget(m_view, 1);
    m_hint = label({}, center, "muted");
    m_hint->setContentsMargins(15, 7, 10, 0);
    centerLayout->addWidget(m_hint);
    workspace->addWidget(center, 1);

    auto right = new QFrame(central);
    right->setObjectName("panel");
    right->setFixedWidth(294);
    auto rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(12, 12, 12, 8);
    rightLayout->addWidget(label("Параметры сцены", right, "heading"));
    m_tabs = new QTabWidget(right);
    m_tabs->setObjectName("inspector");
    m_tabs->addTab(scrollPanel(buildObjectPanel()), "Фигура");
    m_tabs->addTab(scrollPanel(buildLightPanel()), "Свет");
    m_tabs->addTab(scrollPanel(buildCameraPanel()), "Камера");
    rightLayout->addWidget(m_tabs, 1);
    workspace->addWidget(right);

    m_notice = label({}, central, "notice");
    m_notice->setContentsMargins(20, 0, 20, 8);
    m_notice->hide();
    root->addWidget(m_notice);

    m_scene = std::make_shared<QGraphicsScene>();
    m_view->setScene(m_scene.get());
    m_view->viewport()->installEventFilter(this);
    ManagerSolution::getManager<DrawManager>()->setDrawer(QtDrawerFactory(m_scene).createDrawer());

    m_redraw = new QTimer(this);
    m_redraw->setSingleShot(true);
    connect(m_redraw, &QTimer::timeout, this, &MainWindow::drawScene);
    connect(m_objects, &QListWidget::currentRowChanged, this, &MainWindow::showSelection);
    connect(clear, &QPushButton::clicked, this, [this] {
        runAction([this] {
            m_facade.execute(std::make_shared<ClearSceneCommand>());
            m_names.clear();
            updateList(-1);
        });
    });
    connect(m_remove, &QPushButton::clicked, this, [this] {
        const int row = m_objects->currentRow();
        if (row < 0)
            return;
        runAction([this, row] {
            m_facade.execute(std::make_shared<RemoveObjectCommand>(row));
            m_names.removeAt(row);
            updateList(std::min(row, static_cast<int>(m_names.size()) - 1));
        });
    });
    connect(wireframe, &QCheckBox::toggled, this, [this](bool checked) {
        ManagerSolution::getManager<DrawManager>()->setWireframe(checked);
        drawScene();
    });
}

QWidget *MainWindow::buildObjectPanel()
{
    auto contents = new QWidget;
    auto form = new QVBoxLayout(contents);
    form->setContentsMargins(1, 10, 5, 8);
    form->setSpacing(7);
    m_selection = label({}, contents, "heading");
    m_selection->setWordWrap(true);
    form->addWidget(m_selection);

    m_geometry = new QWidget(contents);
    auto geometry = new QVBoxLayout(m_geometry);
    geometry->setContentsMargins(0, 0, 0, 0);
    geometry->setSpacing(6);
    section(geometry, "Геометрия");
    m_width = number(m_geometry, 0.2, 20, 0.1, 2);
    m_width->setObjectName("width");
    m_height = number(m_geometry, 0.2, 20, 0.1, 2);
    m_depth = number(m_geometry, 0.2, 20, 0.1, 2);
    m_slope = number(m_geometry, 15, 90, 1, 1);
    m_slope->setObjectName("slope");
    m_sides = new ArrowSpinBox<QSpinBox>(m_geometry);
    m_sides->setObjectName("sides");
    m_sides->setRange(3, 32);
    m_angleMode = new QCheckBox("Задать высоту углом", m_geometry);
    m_angleMode->setObjectName("pyramidByAngle");
    field(geometry, "Ширина", m_width, &m_widthLabel);
    m_depthRow = field(geometry, "Глубина", m_depth);
    m_angleModeRow = m_angleMode;
    geometry->addWidget(m_angleModeRow);
    m_heightRow = field(geometry, "Высота", m_height);
    m_slopeRow = field(geometry, "Наклон, °", m_slope);
    m_sidesRow = field(geometry, "Стороны основания", m_sides);
    m_faces = label({}, m_geometry, "muted");
    geometry->addWidget(m_faces);
    form->addWidget(m_geometry);

    section(form, "Размещение");
    vectorField(form, "Положение", {"X", "Y", "Z"}, m_objectPosition, -100, 100, 0.2, 2);
    vectorField(form, "Поворот, °", {"X", "Y", "Z"}, m_objectRotation, -360, 360, 5, 1);

    m_material = new QWidget(contents);
    auto material = new QVBoxLayout(m_material);
    material->setContentsMargins(0, 0, 0, 0);
    material->setSpacing(6);
    section(material, "Материал");
    m_finish = new QComboBox(m_material);
    m_finish->setObjectName("finish");
    m_finish->addItems({"Матовая", "Сатиновая", "Глянцевая", "Своя настройка"});
    field(material, "Поверхность", m_finish);
    m_roughness = number(m_material, 0.05, 1, 0.05, 2);
    m_roughness->setObjectName("roughness");
    m_roughness->setToolTip("Меньше — яркий и узкий блик. Больше — широкий и слабый блик.");
    field(material, "Шероховатость", m_roughness);
    connect(m_finish, qOverload<int>(&QComboBox::activated), this, [this](int index) {
        if (index >= 0 && index < static_cast<int>(roughnessPresets.size()))
            m_roughness->setValue(roughnessPresets[index]);
    });
    connect(m_roughness, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [this](double value) {
        updateMaterialPreset(value);
        const auto primitive = selectedPrimitive();
        if (!primitive)
            return;

        runAction([this, primitive, value] {
            auto settings = primitive->settings();
            settings.material.roughness = value;
            m_facade.execute(std::make_shared<EditPrimitiveCommand>(m_objects->currentRow(), settings));
            if (!m_redraw->isActive())
                m_redraw->start(16);
        });
    });
    vectorField(material, "Коэффициенты отражения RGB", {"R", "G", "B"},
                m_reflection, 0, 255, 5, 0);
    form->addWidget(m_material);

    m_apply = new QPushButton("Применить к фигуре", contents);
    m_apply->setObjectName("primary");
    m_apply->setProperty("action", "applyObject");
    form->addSpacing(5);
    form->addWidget(m_apply);
    form->addStretch();

    connect(m_apply, &QPushButton::clicked, this, &MainWindow::applyObject);
    connect(m_angleMode, &QCheckBox::toggled, this, &MainWindow::updateGeometryFields);
    connect(m_sides, qOverload<int>(&QSpinBox::valueChanged), this, &MainWindow::updateGeometryFields);
    return contents;
}

QWidget *MainWindow::buildLightPanel()
{
    auto contents = new QWidget;
    auto form = new QVBoxLayout(contents);
    form->setContentsMargins(1, 10, 5, 8);
    form->setSpacing(10);
    section(form, "Точечный источник");
    Fields position{}, spectrum{};
    vectorField(form, "Положение", {"X", "Y", "Z"}, position, -100, 100, 0.2, 2);
    vectorField(form, "Спектр RGB", {"R", "G", "B"}, spectrum, 0, 255, 5, 0);
    auto intensity = number(contents, 0, 4, 0.1, 2);
    intensity->setObjectName("intensity");
    field(form, "Интенсивность", intensity);
    auto resetFields = [position, spectrum, intensity](const PointLight &light) {
        showVector(position, light.position);
        showSpectrum(spectrum, light.spectrum);
        intensity->setValue(light.intensity);
    };
    resetFields(PointLight{});
    auto apply = new QPushButton("Применить освещение", contents);
    apply->setObjectName("primary");
    apply->setProperty("action", "applyLight");
    auto reset = new QPushButton("Сбросить освещение", contents);
    form->addWidget(apply);
    form->addWidget(reset);
    form->addStretch();
    connect(apply, &QPushButton::clicked, this, [=, this] {
        runAction([=, this] {
            PointLight light{vectorValue(position), spectrumValue(spectrum), intensity->value()};
            m_facade.execute(std::make_shared<SetLightCommand>(light));
            drawScene();
        });
    });
    connect(reset, &QPushButton::clicked, this, [=, this] {
        runAction([=, this] {
            m_facade.execute(std::make_shared<SetLightCommand>(PointLight{}));
            resetFields(PointLight{});
            drawScene();
        });
    });
    return contents;
}

QWidget *MainWindow::buildCameraPanel()
{
    auto contents = new QWidget;
    auto form = new QVBoxLayout(contents);
    form->setContentsMargins(1, 10, 5, 8);
    form->setSpacing(10);
    section(form, "Камера");
    Fields position{}, rotation{};
    vectorField(form, "Положение", {"X", "Y", "Z"}, position, -100, 100, 0.2, 2);
    vectorField(form, "Поворот, °", {"X", "Y", "Z"}, rotation, -360, 360, 5, 1);
    auto resetFields = [position, rotation](const CameraPose &pose) {
        showVector(position, pose.position);
        showVector(rotation, pose.rotation);
    };
    resetFields(CameraPose{});
    auto apply = new QPushButton("Применить ракурс", contents);
    apply->setObjectName("primary");
    apply->setProperty("action", "applyCamera");
    auto reset = new QPushButton("Вернуть исходный ракурс", contents);
    form->addWidget(apply);
    form->addWidget(reset);
    form->addStretch();
    connect(apply, &QPushButton::clicked, this, [=, this] {
        runAction([=, this] {
            m_facade.execute(std::make_shared<SetCameraPoseCommand>(
                CameraPose{vectorValue(position), vectorValue(rotation)}));
            drawScene();
        });
    });
    connect(reset, &QPushButton::clicked, this, [=, this] {
        runAction([=, this] {
            m_facade.execute(std::make_shared<SetCameraPoseCommand>(CameraPose{}));
            resetFields(CameraPose{});
            drawScene();
        });
    });
    return contents;
}

void MainWindow::addPrimitive(PrimitiveKind kind)
{
    runAction([this, kind] {
        const auto index = static_cast<size_t>(kind);
        const auto count = m_names.size();
        PrimitiveSettings settings;
        settings.kind = kind;
        settings.width = kind == PrimitiveKind::Box ? 3.4 : 2.6;
        settings.depth = kind == PrimitiveKind::Box ? 1.9 : 2.8;
        settings.height = kind == PrimitiveKind::Box ? 1.55 : 2.8;
        settings.position = count == 0 ? Vertex{} : Vertex(count == 1 ? 1.05 : 0.2, count == 2 ? 0.85 : 0, 0.5);
        settings.material.reflection = primitiveColors[index];
        m_facade.execute(std::make_shared<EditPrimitiveCommand>(settings));
        m_names << names[index];
        m_tabs->setCurrentIndex(0);
        updateList(count);
    });
}

void MainWindow::updateList(int selectedRow)
{
    {
        const QSignalBlocker block(m_objects);
        m_objects->clear();
        m_objects->addItems(m_names);
        m_objects->setCurrentRow(selectedRow);
    }
    const int count = m_names.size();
    m_count->setText(QString("%1 / 3").arg(count));
    for (auto button : m_library)
        button->setEnabled(count < 3);
    m_hint->setText(count ? "Перетащите сцену левой кнопкой мыши, чтобы повернуть композицию."
                          : "Добавьте фигуру из библиотеки слева.");
    m_hint->setWordWrap(true);
    m_view->viewport()->setCursor(count ? Qt::OpenHandCursor : Qt::ArrowCursor);
    showSelection();
    drawScene();
}

void MainWindow::showSelection()
{
    const int row = m_objects->currentRow();
    const auto primitive = selectedPrimitive();
    const bool selected = primitive != nullptr;
    m_remove->setEnabled(selected);
    m_apply->setEnabled(selected);
    m_geometry->setVisible(selected);
    m_material->setVisible(selected);
    for (auto spin : m_objectPosition)
        spin->setEnabled(selected);
    for (auto spin : m_objectRotation)
        spin->setEnabled(selected);
    if (!selected)
    {
        m_selection->setText("Фигура не выбрана");
        return;
    }

    m_selection->setText(m_names[row]);
    const auto &s = primitive->settings();
    showVector(m_objectPosition, primitive->getCenter());
    showVector(m_objectRotation, s.rotation);
    m_width->setValue(s.width);
    m_height->setValue(s.height);
    m_depth->setValue(s.depth);
    m_sides->setValue(s.sides);
    m_angleMode->setChecked(s.pyramidByAngle);
    updateGeometryFields();
    m_slope->setValue(s.slope);
    {
        const QSignalBlocker block(m_roughness);
        m_roughness->setValue(s.material.roughness);
    }
    updateMaterialPreset(m_roughness->value());
    showSpectrum(m_reflection, s.material.reflection);
}

void MainWindow::updateGeometryFields()
{
    const auto primitive = selectedPrimitive();
    if (!primitive)
        return;
    const auto kind = primitive->settings().kind;
    const bool pyramid = kind == PrimitiveKind::Pyramid;
    const bool prism = kind == PrimitiveKind::Prism;
    const bool cube = kind == PrimitiveKind::Cube;
    const bool useAngle = pyramid && m_angleMode->isChecked();
    m_widthLabel->setText(cube ? "Ребро" : prism ? "Диаметр основания" : "Ширина");
    m_depthRow->setVisible(kind == PrimitiveKind::Box);
    m_heightRow->setVisible(!cube && !useAngle);
    m_sidesRow->setVisible(prism);
    m_angleModeRow->setVisible(pyramid);
    m_slopeRow->setVisible(prism || useAngle);
    m_slope->setRange(prism ? 35 : 15, prism ? 90 : 85);
    m_slope->setToolTip(prism ? "Угол опорной боковой грани к основанию. 90° — прямая призма."
                             : "Угол между боковой гранью и основанием.");
    m_faces->setText(QString("Граней: %1").arg(prism ? m_sides->value() + 2 : pyramid ? 5 : 6));
}

void MainWindow::applyObject()
{
    const int row = m_objects->currentRow();
    const auto primitive = selectedPrimitive();
    if (!primitive)
        return;
    runAction([this, row, primitive] {
        auto s = primitive->settings();
        s.width = m_width->value();
        s.height = m_height->value();
        s.depth = m_depth->value();
        s.sides = m_sides->value();
        s.slope = m_slope->value();
        s.pyramidByAngle = m_angleMode->isChecked();
        s.position = vectorValue(m_objectPosition);
        s.rotation = vectorValue(m_objectRotation);
        s.material.reflection = spectrumValue(m_reflection);
        s.material.roughness = m_roughness->value();
        m_facade.execute(std::make_shared<EditPrimitiveCommand>(row, s));
        showSelection();
        drawScene();
    });
}

std::shared_ptr<PrimitiveModel> MainWindow::selectedPrimitive() const
{
    const int row = m_objects->currentRow();
    if (row < 0)
        return {};
    return std::dynamic_pointer_cast<PrimitiveModel>(
        ManagerSolution::getManager<SceneManager>()->getObject(row));
}

void MainWindow::updateMaterialPreset(double roughness)
{
    const auto preset = std::find_if(roughnessPresets.begin(), roughnessPresets.end(),
                                     [roughness](double value) { return std::abs(value - roughness) < EPS; });
    m_finish->setCurrentIndex(static_cast<int>(preset - roughnessPresets.begin()));
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (!m_redraw || watched != m_view->viewport())
        return QMainWindow::eventFilter(watched, event);

    if (event->type() == QEvent::Resize)
        m_redraw->start(20);

    if (event->type() == QEvent::UngrabMouse && m_dragPosition)
    {
        m_dragPosition.reset();
        m_view->viewport()->setCursor(Qt::OpenHandCursor);
    }

    if (event->type() == QEvent::MouseButtonPress || event->type() == QEvent::MouseButtonRelease ||
        event->type() == QEvent::MouseMove)
    {
        const auto mouse = static_cast<QMouseEvent *>(event);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        const auto position = mouse->position();
#else
        const auto position = mouse->localPos();
#endif
        if (event->type() == QEvent::MouseButtonPress && mouse->button() == Qt::LeftButton &&
            !m_names.isEmpty())
        {
            m_dragPosition = position;
            m_view->viewport()->setCursor(Qt::ClosedHandCursor);
            return true;
        }

        if (m_dragPosition && mouse->buttons().testFlag(Qt::LeftButton) &&
            event->type() == QEvent::MouseMove)
        {
            const auto delta = position - *m_dragPosition;
            m_dragPosition = position;
            constexpr double radiansPerPixel = 0.009;
            m_facade.execute(std::make_shared<RotateCompositionCommand>(
                delta.y() * radiansPerPixel, delta.x() * radiansPerPixel));
            if (!m_redraw->isActive())
                m_redraw->start(16);
            return true;
        }

        if (m_dragPosition && !mouse->buttons().testFlag(Qt::LeftButton))
        {
            m_dragPosition.reset();
            m_view->viewport()->setCursor(Qt::OpenHandCursor);
            return true;
        }
    }

    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::drawScene()
{
    const auto area = m_view->viewport()->size();
    m_scene->setSceneRect(0, 0, area.width(), area.height());
    m_facade.execute(std::make_shared<DrawSceneCommand>());
}

void MainWindow::runAction(const std::function<void()> &action)
{
    try
    {
        action();
        m_notice->hide();
    }
    catch (const std::exception &error)
    {
        const auto message = QString::fromUtf8(error.what()).trimmed();
        const auto detail = message.lastIndexOf(": ");
        m_notice->setText(detail >= 0 ? message.mid(detail + 2) : message);
        m_notice->show();
    }
}
