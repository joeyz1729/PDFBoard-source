// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <QtWidgets>

// Presentation only: no network or installation state lives in this window.
class PDFBoardUpdateDialog : public QDialog {
public:
 explicit PDFBoardUpdateDialog(QWidget* parent):QDialog(parent) {
  setAttribute(Qt::WA_DeleteOnClose);
  setObjectName("pdfBoardUpdateDialog");
  setWindowTitle(QStringLiteral("PDFBoard 软件更新"));
  auto layout=new QVBoxLayout(this);
  layout->setContentsMargins(16,16,16,16);layout->setSpacing(12);
  layout->setSizeConstraint(QLayout::SetNoConstraint);
  content=new QPlainTextEdit(this);content->setObjectName("updateContent");
  content->setReadOnly(true);content->setFrameShape(QFrame::NoFrame);
  content->setMinimumSize(0,0);
  content->setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
  content->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  content->setStyleSheet("QPlainTextEdit { background:#faf9f5; color:#141413; font-family:'Microsoft YaHei UI'; font-size:14px; }");
  QScroller::grabGesture(content->viewport(),QScroller::TouchGesture);
  layout->addWidget(content,1);
  actions=new QGridLayout;actions->setSpacing(8);layout->addLayout(actions);
  resize(640,520);
 }
 void setButtons(const QList<QPushButton*>& value) { buttons=value;arrangeButtons(); }
 void setContent(const QString& text) {
  if(content->toPlainText()==text)return;
  const int position=content->verticalScrollBar()->value();
  content->setPlainText(text);content->verticalScrollBar()->setValue(position);
 }
 QPlainTextEdit* content;
 void fitToScreen(bool center=false) {
  if(fitting || !screen())return;
  fitting=true;
  const QRect area=screen()->availableGeometry().adjusted(12,12,-12,-12);
  const QSize frameExtra=frameGeometry().size()-size();
  resize(QSize(640,520).boundedTo(QSize(qMax(1,area.width()-frameExtra.width()),qMax(1,area.height()-frameExtra.height()))));
  QPoint top=center?area.center()-QPoint(frameGeometry().width()/2,frameGeometry().height()/2):frameGeometry().topLeft();
  top.setX(qBound(area.left(),top.x(),qMax(area.left(),area.right()-frameGeometry().width()+1)));
  top.setY(qBound(area.top(),top.y(),qMax(area.top(),area.bottom()-frameGeometry().height()+1)));
  move(top);fitting=false;
 }
protected:
 void showEvent(QShowEvent* event) override {
  QDialog::showEvent(event);
  if(!connected && windowHandle()) {
   connected=true;
   connect(windowHandle(),&QWindow::screenChanged,this,[this](QScreen*){watchScreen();fitToScreen();});
   watchScreen();
  }
  content->verticalScrollBar()->setValue(0);
  fitToScreen(true);
  QTimer::singleShot(0,this,[this]{fitToScreen(true);});
 }
 void resizeEvent(QResizeEvent* event) override { QDialog::resizeEvent(event);arrangeButtons(); }
 bool event(QEvent* event) override {
  const bool result=QDialog::event(event);
  if(event->type()==QEvent::DevicePixelRatioChange)QTimer::singleShot(0,this,[this]{fitToScreen();});
  return result;
 }
private:
 void watchScreen() {
  disconnect(geometryConnection);disconnect(dpiConnection);
  if(screen()) {
   geometryConnection=connect(screen(),&QScreen::availableGeometryChanged,this,[this]{fitToScreen();});
   dpiConnection=connect(screen(),&QScreen::logicalDotsPerInchChanged,this,[this]{fitToScreen();});
  }
 }
 void arrangeButtons() {
  if(!actions)return;
  int needed=0,count=0;
  for(auto button:buttons)if(!button->isHidden()){needed+=button->sizeHint().width();++count;}
  needed+=qMax(0,count-1)*8;
  const int columns=needed>width()-32?2:4;
  while(auto item=actions->takeAt(0))delete item;
  int index=0;
  for(auto button:buttons)if(!button->isHidden()){actions->addWidget(button,index/columns,index%columns);++index;}
  for(int i=0;i<4;++i)actions->setColumnStretch(i,i<columns?1:0);
 }
public:
 void refreshButtons(){arrangeButtons();}
private:
 QGridLayout* actions=nullptr;
 QList<QPushButton*> buttons;
 bool fitting=false,connected=false;
 QMetaObject::Connection geometryConnection,dpiConnection;
};
