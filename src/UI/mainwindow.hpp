#pragma once

#include <QMainWindow>
#include <QPointF>
#include <QStringList>
#include <array>
#include <functional>
#include <optional>
#include "Facade.hpp"
#include "PrimitiveModel.hpp"

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QGraphicsScene;
class QGraphicsView;
class QLabel;
class QListWidget;
class QPushButton;
class QSpinBox;
class QTabWidget;
class QTimer;

class MainWindow final : public QMainWindow
{
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    using VectorFields = std::array<QDoubleSpinBox *, 3>;

    void buildInterface();
    QWidget *buildObjectPanel();
    QWidget *buildLightPanel();
    QWidget *buildCameraPanel();
    void addPrimitive(PrimitiveKind kind);
    void updateList(int selectedRow);
    void showSelection();
    void updateGeometryFields();
    void updateMaterialPreset(double roughness);
    std::shared_ptr<PrimitiveModel> selectedPrimitive() const;
    void applyObject();
    void drawScene();
    void runAction(const std::function<void()> &action);

    Facade m_facade;
    std::shared_ptr<QGraphicsScene> m_scene;
    QGraphicsView *m_view = nullptr;
    QListWidget *m_objects = nullptr;
    QLabel *m_count = nullptr;
    QLabel *m_notice = nullptr;
    QLabel *m_hint = nullptr;
    QLabel *m_selection = nullptr;
    QPushButton *m_remove = nullptr;
    QPushButton *m_apply = nullptr;
    QTabWidget *m_tabs = nullptr;
    QTimer *m_redraw = nullptr;
    std::optional<QPointF> m_dragPosition;
    std::array<QPushButton *, 4> m_library{};
    QStringList m_names;

    QWidget *m_geometry = nullptr;
    QWidget *m_material = nullptr;
    QLabel *m_widthLabel = nullptr;
    QWidget *m_depthRow = nullptr;
    QWidget *m_heightRow = nullptr;
    QWidget *m_sidesRow = nullptr;
    QWidget *m_angleModeRow = nullptr;
    QWidget *m_slopeRow = nullptr;
    QLabel *m_faces = nullptr;
    QDoubleSpinBox *m_width = nullptr;
    QDoubleSpinBox *m_depth = nullptr;
    QDoubleSpinBox *m_height = nullptr;
    QDoubleSpinBox *m_slope = nullptr;
    QSpinBox *m_sides = nullptr;
    QCheckBox *m_angleMode = nullptr;
    QComboBox *m_finish = nullptr;
    QDoubleSpinBox *m_roughness = nullptr;
    VectorFields m_objectPosition{}, m_objectRotation{}, m_reflection{};
};
