#pragma once
#include <functional>
#include <QImageReader>
#include <QPainter>
#include <QRegularExpression>
#include <QWidget>

class Backdrop : public QWidget {
public:
    using QWidget::QWidget;
    QPixmap picture;
    bool dark=true;
    qreal shade=65;
    QPixmap scaled;
    bool load(const QString &file) {
        scaled={};
        if (file.isEmpty()) { picture={}; return true; }
        QImageReader r(file);
        r.setAutoTransform(true);
        QSize size=r.size();
        if (!size.isValid()) return false;
        if (size.width()>3840 || size.height()>3840)
            r.setScaledSize(size.scaled(3840,3840,Qt::KeepAspectRatio));
        auto image=r.read();
        if (image.isNull()) return false;
        picture=QPixmap::fromImage(image);
        return true;
    }
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        QColor base(dark ? "#101722":"#f2f6fc");
        p.fillRect(rect(),base);
        if (picture.isNull()) return;
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        QSize target=picture.size().scaled(size(),Qt::KeepAspectRatioByExpanding);
        if (scaled.size()!=target) scaled=picture.scaled(target,Qt::IgnoreAspectRatio,Qt::SmoothTransformation);
        p.drawPixmap((width()-target.width())/2,(height()-target.height())/2,scaled);
        base.setAlphaF(shade/100.0);
        p.fillRect(rect(),base);
    }
};

// Transform the original semantic colors while retaining the accent hues.
inline QString nightColors(QString css) {
    static QRegularExpression pattern("(background(?:-color)?|color|border[^:;{}]*)\\s*:\\s*[^;{}#]*?(#[a-fA-F0-9]{6})\\b");
    auto matches=pattern.globalMatch(css);
    QString result;
    int from=0;
    while (matches.hasNext()) {
        auto m=matches.next();
        QColor c(m.captured(2));
        bool text=m.captured(1)=="color";
        bool border=m.captured(1).startsWith("border");
        if (border) c=QColor("#35445a");
        else if (text) {
            if (c.saturationF()>.31) c.setHslF(c.hslHueF(),.75,.73);
            else c=QColor(c.lightness()<105 || c.lightness()>220 ? "#e9eff9":"#aebed2");
        } else if (c.lightness()>190) {
            if (c.saturationF()>.55 && c.lightness()<247) c.setHslF(c.hslHueF(),.42,.21);
            else c=QColor(c.lightness()>250 ? "#131d2b":"#1c2839");
        }
        result+=css.mid(from,m.capturedStart(2)-from)+c.name();
        from=m.capturedEnd(2);
    }
    return result+css.mid(from);
}

#include <QCheckBox>
#include <QSlider>
#include <QMouseEvent>
#include <QVariantAnimation>
#include <QPainterPath>
#include <QTimer>

class ThemeSwitch final : public QCheckBox {
    QVariantAnimation slide;
    qreal t=0;
public:
    ThemeSwitch(const QString &text,bool dark,QWidget *parent):QCheckBox(text,parent),t(dark?1.:0.) {
        setChecked(dark);
        setCursor(Qt::PointingHandCursor);
        setFixedHeight(38);
        slide.setDuration(230);
        slide.setEasingCurve(QEasingCurve::InOutCubic);
        connect(&slide,&QVariantAnimation::valueChanged,this,[this](QVariant v){t=v.toReal();update();});
        connect(this,&QCheckBox::toggled,this,[this](bool on){
            slide.stop(); slide.setStartValue(t); slide.setEndValue(on?1.:0.); slide.start();
        });
    }
protected:
    bool hitButton(const QPoint &p) const override {return rect().contains(p);}
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(isChecked()?QColor("#dfebfd"):QColor("#24354d"));
        p.drawText(rect().adjusted(4,0,-66,0),Qt::AlignVCenter|Qt::AlignLeft,text());
        p.translate(width()-62,5);
        p.setPen(hasFocus()?QPen(QColor("#70aaff"),1.4):QPen(Qt::NoPen));
        p.setBrush(QColor::fromRgbF(.82-.56*t,.89-.51*t,.98-.34*t));
        p.drawRoundedRect(QRectF(0,0,60,28),14,14);
        p.translate(14+32*t,14);
        p.setPen(Qt::NoPen); p.setBrush(Qt::white);
        p.drawEllipse(QPointF(),11.5,11.5);
        p.rotate(t*90);
        p.setOpacity(1-t);
        p.setBrush(QColor("#ee941b"));
        p.drawEllipse(QPointF(),4.2,4.2);
        p.setPen(QPen(QColor("#ee941b"),1.5,Qt::SolidLine,Qt::RoundCap));
        for(int i=0;i<8;i++){p.drawLine(QPointF(0,6.2),QPointF(0,7.8));p.rotate(45);}
        p.rotate(-90);
        p.setOpacity(t);
        QPainterPath moon,cut;
        moon.addEllipse(QPointF(),7,7);cut.addEllipse(QPointF(3.6,-3.3),6.5,6.5);
        p.fillPath(moon.subtracted(cut),QColor("#416abe"));
    }
};

class ShadeSlider final : public QSlider {
    QVariantAnimation ease;
    qreal shown=0;
    void track(qreal x) {
        const qreal pos=qBound(0.,(x-10)/qMax(1,width()-20),1.);
        setValue(minimum()+qRound(pos*(maximum()-minimum())));
    }
public:
    bool dark;
    std::function<void(qreal)> render;
    ShadeSlider(int start,bool night,QWidget *parent):QSlider(Qt::Horizontal,parent),dark(night) {
        setFixedHeight(24); setRange(15,95);setValue(start); shown=value();
        setCursor(Qt::PointingHandCursor);
        ease.setDuration(110);ease.setEasingCurve(QEasingCurve::OutCubic);
        connect(&ease,&QVariantAnimation::valueChanged,this,[this](QVariant v){
            shown=v.toReal();update(); if(render)render(shown);
        });
        connect(this,&QSlider::valueChanged,this,[this](int v){
            ease.stop();ease.setStartValue(shown);ease.setEndValue(double(v));ease.start();
        });
    }
protected:
    void mousePressEvent(QMouseEvent *e) override {
        if(e->button()==Qt::LeftButton){setSliderDown(true);track(e->position().x());}
    }
    void mouseMoveEvent(QMouseEvent *e) override {if(isSliderDown())track(e->position().x());}
    void mouseReleaseEvent(QMouseEvent *e) override {if(e->button()==Qt::LeftButton)setSliderDown(false);}
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        const qreal x=10+(width()-20)*(shown-minimum())/(maximum()-minimum());
        if(!isEnabled())p.setOpacity(.48);
        QColor accent(dark?"#70adfa":"#367fe2");
        p.setPen(QPen(QColor(dark?"#36455c":"#cdd9e9"),4,Qt::SolidLine,Qt::RoundCap));
        p.drawLine(QPointF(10,12),QPointF(width()-10,12));
        p.setPen(QPen(accent,4,Qt::SolidLine,Qt::RoundCap));p.drawLine(QPointF(10,12),QPointF(x,12));
        p.setBrush(Qt::white);p.setPen(QPen(accent,2));
        const int r=isSliderDown()||hasFocus()?7:6;
        p.drawEllipse(QPointF(x,12),r,r);
    }
};

#include <QComboBox>
class ChoiceBox final : public QComboBox {
public:
    using QComboBox::QComboBox;
protected:
    void paintEvent(QPaintEvent *event) override {
        QComboBox::paintEvent(event);
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(palette().color(QPalette::ButtonText),1.5,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        p.translate(width()-13,height()/2);
        p.drawPolyline(QPolygonF{QPointF(-4,-2),QPointF(0,2),QPointF(4,-2)});
    }
};

#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QLabel>
inline void fadeTheme(QWidget *root, QWidget *toggle, const QPixmap &previous) {
    auto *overlay=new QLabel(root);
    overlay->setGeometry(root->rect());
    overlay->setAttribute(Qt::WA_TransparentForMouseEvents);
    overlay->setPixmap(previous);
    overlay->setMask(QRegion(root->rect()).subtracted(QRect(toggle->mapTo(root,QPoint()),toggle->size())));
    auto *opacity=new QGraphicsOpacityEffect(overlay);
    overlay->setGraphicsEffect(opacity);
    auto *fade=new QPropertyAnimation(opacity,"opacity",overlay);
    fade->setStartValue(1.);fade->setEndValue(0.);
    fade->setDuration(210);fade->setEasingCurve(QEasingCurve::InOutQuad);
    QObject::connect(fade,&QPropertyAnimation::finished,overlay,&QWidget::deleteLater);
    overlay->show();overlay->raise();fade->start();
}
