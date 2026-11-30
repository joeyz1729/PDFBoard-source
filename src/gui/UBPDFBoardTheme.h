// SPDX-License-Identifier: GPL-3.0-only
#ifndef UBPDFBOARDTHEME_H
#define UBPDFBOARDTHEME_H
#include <QIcon>
#include <QFile>
#include <QPainter>
#include <QSvgRenderer>
#include <QHash>
#include <QGraphicsDropShadowEffect>
#include <QString>
#include <QComboBox>
#include <QListView>
#include <QStyledItemDelegate>
namespace PDFBoardTheme {
// Explicit icon states prevent platform-blue or illegible icons on selected controls.
inline QIcon icon(const QString& name, bool primary = false) {
    static QHash<QString,QIcon> cache;
    const QString key=name+(primary ? "/primary" : "/neutral");
    if(cache.contains(key))return cache.value(key);
    // Preserve the approved artwork, including its warm shading, in every active state.
    static const QStringList mainNames={"folder","layout-sidebar","hand-stop","lasso","pencil","eraser","laser","arrow-back-up","arrow-forward-up","file-plus","maximize","fit-width","chevron-up","chevron-down","minimize","save"};
    static const QStringList extraNames={"highlight","line","square","circle","oval","copy","cut","clipboard","trash","photo","pin","settings","zoom-in","zoom-out","save-as","pointer"};
    int cell=mainNames.indexOf(name);
    const bool main=cell>=0;
    if(!main)cell=extraNames.indexOf(name);
    if(cell>=0) {
        static const QImage mainAtlas(":/pdfboard/approved-b.png");
        static const QImage extraAtlas(":/pdfboard/approved-b-extra.png");
        const auto& atlas=main?mainAtlas:extraAtlas;
        const int x=cell%4,y=cell/4;
        const QImage sprite=atlas.copy(x*atlas.width()/4,y*atlas.height()/4,
            (x+1)*atlas.width()/4-x*atlas.width()/4,(y+1)*atlas.height()/4-y*atlas.height()/4);
        QIcon result;
        for(int size:{24,30,32,36,48,60,64,72,96}) {
            const auto pixels=QPixmap::fromImage(sprite.scaled(size,size,Qt::KeepAspectRatio,Qt::FastTransformation));
            for(auto state:{QIcon::Off,QIcon::On}) {
                for(auto mode:{QIcon::Normal,QIcon::Active,QIcon::Selected})result.addPixmap(pixels,mode,state);
                QPixmap disabled(pixels.size());disabled.fill(Qt::transparent);
                QPainter painter(&disabled);painter.setOpacity(.35);painter.drawPixmap(0,0,pixels);painter.end();
                result.addPixmap(disabled,QIcon::Disabled,state);
            }
        }
        cache.insert(key,result);return result;
    }
    primary=false;
    QFile file(":/pdfboard/"+name+".svg");
    if(!file.open(QIODevice::ReadOnly))return QIcon();
    const QByteArray svg=file.readAll(); QIcon result;
    for(auto mode:{QIcon::Normal,QIcon::Active,QIcon::Selected,QIcon::Disabled})
        for(auto state:{QIcon::Off,QIcon::On}) {
            const QByteArray color=mode==QIcon::Disabled ? "#9c968b" :
                state==QIcon::On ? (primary ? "#141413" : "#a9573d") : (primary ? "#faf9f5" : "#141413");
            QByteArray tinted=svg; tinted.replace("#334155",color);
            if(mode==QIcon::Disabled) {
                for(const auto shade:{"#d97757","#edb49b","#899783","#c4b79f","#c5a466"}) tinted.replace(shade,"#9c968b");
                tinted.replace("#faf9f5","#c9c4b9");tinted.replace("#f0eee6","#c9c4b9");
            } else if(primary && state==QIcon::On) tinted.replace("#d97757","#faf9f5");
            QSvgRenderer renderer(tinted);
            QPixmap base(24,24);base.fill(Qt::transparent);
            QPainter painter(&base);painter.setRenderHint(QPainter::Antialiasing,false);renderer.render(&painter);painter.end();
            for(int size:{24,30,36,48,60,72,96})
                result.addPixmap(base.scaled(size,size,Qt::IgnoreAspectRatio,Qt::FastTransformation),mode,state);
        }
    cache.insert(key,result);return result;
}
inline void elevate(QWidget* panel) {
    auto shadow=new QGraphicsDropShadowEffect(panel);
    shadow->setBlurRadius(4);shadow->setOffset(0,1);shadow->setColor(QColor(20,20,19,25));
    panel->setGraphicsEffect(shadow);
}
// Warm Pixel: ivory paper, charcoal ink, terracotta accent. Logical pixels follow Windows DPI scaling.
inline QString controls() { return QStringLiteral(
    "QMenu, QDialog { background: #faf9f5; color: #141413; font-family: 'Microsoft YaHei UI'; font-size: 14px; }"
    "QMenu { border: 1px solid #bcb4a5; border-radius: 0px; padding: 8px; }"
    "QMenu::item { background: transparent; color: #141413; border: 0; min-height: 28px; padding: 12px 28px; border-radius: 0px; }"
    "QMenu::item:selected { background: #f1e4d2; color: #a9573d; }"
    "QMenu::item:disabled { color: #8b857b; }"
    "QMenu::separator { height: 1px; border: 0; background: #ded9ce; margin: 6px 12px; }"
    "QComboBox, QDoubleSpinBox { background: #f0eee6; color: #141413; border: 1px solid #cbc5b8; border-radius: 0px; min-height: 32px; padding: 6px 14px; font-family: 'Microsoft YaHei UI'; font-size: 14px; }"
    "QComboBox { padding-right: 38px; }"
    "QComboBox:hover, QDoubleSpinBox:hover { background: #eee7dc; border-color: #a9573d; }"
    "QComboBox:focus, QComboBox:on, QDoubleSpinBox:focus { background: #faf9f5; border-color: #d97757; }"
    "QComboBox::drop-down { subcontrol-origin: padding; subcontrol-position: top right; width: 32px; border: 0; background: transparent; }"
    "QComboBox::down-arrow { image: url(:/pdfboard/chevron-down.svg); width: 16px; height: 16px; }"
    "QComboBox::down-arrow:on { image: url(:/pdfboard/chevron-up.svg); }"
    "QComboBox QAbstractItemView { background: #faf9f5; color: #141413; border: 1px solid #cbc5b8; border-radius: 0px; padding: 6px; outline: 0; font-family: 'Microsoft YaHei UI'; font-size: 14px; selection-background-color: #f1e4d2; selection-color: #a9573d; }"
    "QComboBox QAbstractItemView::item { min-height: 44px; padding: 0 12px; border: 0; border-radius: 0px; }"
    "QComboBox QAbstractItemView::item:selected { background: #f1e4d2; color: #a9573d; }"
    "QComboBox QAbstractItemView::item:hover { background: #eee7dc; }"
    "QDoubleSpinBox { padding-right: 34px; }"
    "QDoubleSpinBox::up-button { subcontrol-origin: border; subcontrol-position: top right; width: 30px; border: 0; background: transparent; }"
    "QDoubleSpinBox::down-button { subcontrol-origin: border; subcontrol-position: bottom right; width: 30px; border: 0; background: transparent; }"
    "QDoubleSpinBox::up-arrow { image: url(:/pdfboard/chevron-up.svg); width: 14px; height: 14px; }"
    "QDoubleSpinBox::down-arrow { image: url(:/pdfboard/chevron-down.svg); width: 14px; height: 14px; }"
    "QPushButton { background: #faf9f5; color: #141413; border: 1px solid #bcb4a5; border-radius: 0px; min-height: 32px; padding: 6px 18px; }"
    "QPushButton:hover { background: #f1e4d2; } QPushButton:pressed { background: #e6e3da; }"
    "QPushButton:focus { border-color: #d97757; }"
    "QPushButton#primaryAction { background: #d97757; color: #141413; border-color: #d97757; font-weight: 600; }"
    "QPushButton#primaryAction:hover { background: #e28a6d; }"
    "QPushButton#primaryAction:pressed { background: #cc7052; }"
    "QPushButton:disabled { background: #f1ece3; color: #8b857b; border-color: #ded9ce; }"
    "QLineEdit, QSpinBox { background: #faf9f5; color: #141413; border: 1px solid #bcb4a5; border-radius: 0px; padding: 6px; selection-background-color: #e6e3da; selection-color: #141413; }"
    "QLineEdit:focus, QSpinBox:focus { border-color: #d97757; }"
    "QToolTip { color: #141413; background: #faf9f5; border: 1px solid #bcb4a5; padding: 7px 10px; }"
    "QCheckBox, QRadioButton { color: #141413; spacing: 8px; padding: 4px; }"
    "QCheckBox::indicator, QRadioButton::indicator { width: 20px; height: 20px; border: 1px solid #c2b4a0; background: #faf9f5; border-radius: 0px; }"
    "QRadioButton::indicator { border-radius: 0px; }"
    "QCheckBox::indicator:checked { background: #d97757; border-color: #d97757; image: url(:/pdfboard/check.svg); }"
    "QRadioButton::indicator:checked { background: #d97757; border-color: #d97757; image: url(:/pdfboard/dot.svg); }"
    "QCheckBox::indicator:hover, QRadioButton::indicator:hover { border-color: #d97757; }"
    "QCheckBox::indicator:disabled, QRadioButton::indicator:disabled { background: #ded9ce; border-color: #bcb4a5; }"
    "QSlider::groove:horizontal { height: 6px; border: 1px solid #bcb4a5; border-radius: 0px; background: #e9e0d3; }"
    "QSlider::sub-page:horizontal { background: #d97757; border-radius: 0px; }"
    "QSlider::handle:horizontal { width: 22px; margin: -9px 0; border-radius: 0px; border: 1px solid #d97757; background: #faf9f5; }"
    "QSlider::groove:vertical { width: 6px; border: 1px solid #bcb4a5; border-radius: 0px; background: #e9e0d3; }"
    "QSlider::add-page:vertical { background: #d97757; border-radius: 0px; }"
    "QSlider::handle:vertical { height: 22px; margin: 0 -9px; border-radius: 0px; border: 1px solid #d97757; background: #faf9f5; }"
    "QSlider::handle:hover, QSlider::handle:pressed { background: #f0d8bd; border-color: #d97757; }"
    "QSlider::handle:disabled { background: #ece5d9; border-color: #bcb4a5; }"
    "QScrollBar:vertical { background: #f0eee6; width: 16px; margin: 2px; border-radius: 0px; }"
    "QScrollBar:horizontal { background: #f0eee6; height: 16px; margin: 2px; border-radius: 0px; }"
    "QScrollBar::handle:vertical { min-height: 44px; background: #b2aa9d; border: 1px solid #968c7e; border-radius: 0px; }"
    "QScrollBar::handle:horizontal { min-width: 44px; background: #b2aa9d; border: 1px solid #968c7e; border-radius: 0px; }"
    "QScrollBar::handle:hover { background: #968c7e; } QScrollBar::handle:pressed { background: #d97757; }"
    "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }"
    "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }"
    "QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }"
    "QProgressDialog { background: #faf9f5; color: #141413; }"
    "QProgressBar { background: #f0eee6; color: #141413; border: 1px solid #bcb4a5; border-radius: 0px; min-height: 16px; text-align: center; }"
    "QProgressBar::chunk { background: #d97757; border-radius: 0px; }"
    "QToolButton { background: #f0eee6; color: #141413; border: 1px solid #bcb4a5; border-radius: 0px; padding: 6px; }"
    "QToolButton:hover { background: #f1e4d2; } QToolButton:pressed { background: #e6e3da; }"
    "QPushButton#primaryAction:disabled { background: #e4e0d7; color: #8b857b; border-color: #cbc5b8; }"
    "QPushButton { border-bottom-width: 3px; border-right-width: 3px; }"
    "QPushButton:pressed { border-bottom-color: #a9573d; border-right-color: #a9573d; }"
    "QLabel { color: #625e56; background: transparent; font-size: 14px; }"
); }
// Use a regular list delegate instead of the platform's compact menu delegate.
inline void polishCombo(QComboBox* combo) {
    auto list = new QListView(combo);
    list->setUniformItemSizes(true);
    list->setSpacing(3);
    list->setFrameShape(QFrame::NoFrame);
    list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    combo->setView(list);
    combo->setItemDelegate(new QStyledItemDelegate(list));
    combo->setMaxVisibleItems(8);
    combo->setMinimumHeight(44);
    combo->setIconSize(QSize(20,20));
    if (auto frame = qobject_cast<QFrame*>(list->parentWidget())) frame->setFrameShape(QFrame::NoFrame);
}
inline QString toolbar() { return controls() + QStringLiteral(
    "QToolBar { background: #faf9f5; border: 1px solid #cbc5b8; border-radius: 0px; spacing: 6px; padding: 6px; font-family: 'Microsoft YaHei UI'; }"
    "QToolBar::separator { border: 0; background: #ded9ce; width: 1px; height: 1px; margin: 8px 4px; }"
    "QToolButton { color: #625e56; background: transparent; border: 1px solid transparent; border-radius: 0px; min-width: 42px; height: 48px; min-height: 48px; max-height: 48px; margin: 0; padding: 4px; font-size: 13px; }"
    "QToolButton:hover { background: #eee7dc; }"
    "QToolButton:checked { background: #f1e4d2; border-color: #a9573d; color: #a9573d; }"
    "QToolBar#pdfBoardToolbar QToolButton:checked { background: #d97757; border-color: #a9573d; color: #141413; }"
    "QToolBar#pdfBoardToolbar QToolButton:checked:pressed { background: #cc7052; border-color: #a9573d; }"
    "QToolButton::menu-indicator { image: url(:/pdfboard/chevron-down.svg); width: 10px; height: 10px; subcontrol-position: bottom right; }"
    "QToolButton:pressed { background: #e6e3da; border: 1px solid #d97757; margin: 0; padding: 4px; height: 48px; }"
    "QToolButton:focus { border-color: #d97757; }"
    "QToolButton:disabled { color: #8b857b; }"
    "QToolBar#pdfBoardToolOptions { background: #f0eee6; border-color: #bcb4a5; padding: 4px 8px; }"

    "QToolBar#pdfBoardToolOptions QToolButton { height: 44px; min-height: 44px; max-height: 44px; }"
    "QLabel { padding: 0 8px; }"
    "QToolButton[danger=\"true\"] { color: #a12d35; margin-left: 16px; }"
    "QLabel#pageIndicator { color: #625e56; font-family: 'Segoe UI'; font-size: 15px; font-weight: 600; }"
    "QToolBar#pdfBoardToolbar, QToolBar#pdfBoardFileTools, QToolBar#pdfBoardPageTools { background: #f0eee6; border: 1px solid #aaa397; padding: 1px; spacing: 0; }"
    "QToolBar#pdfBoardToolbar QToolButton, QToolBar#pdfBoardFileTools QToolButton, QToolBar#pdfBoardPageTools QToolButton { color: #68645b; background: transparent; min-width: 44px; max-width: 44px; width: 44px; min-height: 46px; max-height: 46px; height: 46px; padding: 0; border: 1px solid transparent; font-size: 10px; }"
    "QToolBar#pdfBoardToolbar QToolButton:hover, QToolBar#pdfBoardFileTools QToolButton:hover, QToolBar#pdfBoardPageTools QToolButton:hover { background: #e6e3da; }"
    "QToolBar#pdfBoardToolbar QToolButton:checked, QToolBar#pdfBoardFileTools QToolButton:checked, QToolBar#pdfBoardPageTools QToolButton:checked { background: #f1e4d2; color: #a9573d; border-color: #a9573d; }"
    "QToolBar#pdfBoardToolbar QToolButton:pressed, QToolBar#pdfBoardFileTools QToolButton:pressed, QToolBar#pdfBoardPageTools QToolButton:pressed { background: #e6e3da; border-color: #a9573d; padding: 0; }"
    "QToolBar#pdfBoardToolbar::separator { width: 1px; margin: 8px 2px; background: #d3cec2; }"
    "QToolBar#pdfBoardFileTools QToolButton::menu-indicator { image: none; }"

); }
}
#endif
