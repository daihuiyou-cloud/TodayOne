#include "TodayOneWindow.h"

#include <QApplication>
#include <QDate>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QStyle>
#include <QToolButton>
#include <QUuid>
#include <QVBoxLayout>

namespace {

constexpr int kFocusSessionSeconds = 25 * 60;

QToolButton *makeIconButton(const QString &text, const QString &name)
{
    auto *button = new QToolButton;
    button->setObjectName(name);
    button->setText(text);
    button->setCursor(Qt::PointingHandCursor);
    button->setFocusPolicy(Qt::NoFocus);
    return button;
}

QFrame *makeCard(const QString &name)
{
    auto *card = new QFrame;
    card->setObjectName(name);
    card->setAttribute(Qt::WA_StyledBackground, true);
    return card;
}

void repolish(QWidget *widget)
{
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
    widget->update();
}

} // namespace

SunriseIcon::SunriseIcon(QWidget *parent)
    : QWidget(parent)
{
    setFixedSize(190, 118);
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
}

void SunriseIcon::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QColor sunColor(246, 177, 42);
    QPen pen(sunColor, 5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    QRectF arcRect(55, 34, 80, 80);
    painter.drawArc(arcRect, 0, 180 * 16);

    QPainterPath ground;
    ground.moveTo(18, 100);
    ground.cubicTo(55, 94, 66, 84, 95, 84);
    ground.cubicTo(121, 84, 134, 94, 172, 100);
    painter.drawPath(ground);

    const QVector<QLineF> rays = {
        QLineF(95, 8, 95, 23),
        QLineF(62, 19, 70, 32),
        QLineF(35, 47, 50, 54),
        QLineF(128, 32, 137, 19),
        QLineF(141, 54, 156, 47)
    };
    for (const QLineF &ray : rays) {
        painter.drawLine(ray);
    }
}

ProgressRing::ProgressRing(QWidget *parent)
    : QWidget(parent)
{
    setFixedSize(168, 168);
    setCursor(Qt::PointingHandCursor);
}

void ProgressRing::setProgress(qreal progress)
{
    m_progress = qBound(0.0, progress, 1.0);
    update();
}

void ProgressRing::setRunning(bool running)
{
    m_running = running;
    update();
}

void ProgressRing::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QPointF center(width() / 2.0, height() / 2.0);
    painter.setPen(Qt::NoPen);

    painter.setBrush(QColor(121, 190, 101, 28));
    painter.drawEllipse(center, 82, 82);

    painter.setBrush(QColor(121, 190, 101, 42));
    painter.drawEllipse(center, 60, 60);

    painter.setBrush(QColor(95, 181, 91));
    painter.drawEllipse(center, 42, 42);

    if (m_progress > 0.0) {
        QRectF arcRect(center.x() - 70, center.y() - 70, 140, 140);
        QPen pen(QColor(92, 177, 85, 130), 6, Qt::SolidLine, Qt::RoundCap);
        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);
        painter.drawArc(arcRect, 90 * 16, static_cast<int>(-360 * 16 * m_progress));
    }

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(255, 255, 255, 235));
    if (m_running) {
        painter.drawRoundedRect(QRectF(center.x() - 10, center.y() - 10, 20, 20), 4, 4);
    } else {
        QPainterPath play;
        play.moveTo(center.x() - 6, center.y() - 12);
        play.lineTo(center.x() + 13, center.y());
        play.lineTo(center.x() - 6, center.y() + 12);
        play.closeSubpath();
        painter.drawPath(play);
    }
}

void ProgressRing::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        emit clicked();
    }
    QWidget::mousePressEvent(event);
}

TaskRow::TaskRow(const Task &task, QWidget *parent)
    : QFrame(parent)
    , m_task(task)
{
    setObjectName(QStringLiteral("taskRow"));
    setProperty("focused", false);
    setAttribute(Qt::WA_StyledBackground, true);
    setCursor(Qt::PointingHandCursor);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(22, 8, 22, 8);
    layout->setSpacing(16);

    m_doneButton = makeIconButton(QString(), QStringLiteral("doneButton"));
    m_doneButton->setFixedSize(34, 34);
    connect(m_doneButton, &QToolButton::clicked, this, [this] { emit toggled(m_task.id); });

    m_title = new QLabel(task.title);
    m_title->setObjectName(QStringLiteral("taskTitle"));
    m_title->setWordWrap(true);

    m_period = new QLabel(QStringLiteral("%1  %2").arg(periodIcon(task.period), periodName(task.period)));
    m_period->setObjectName(QStringLiteral("periodLabel"));
    m_period->setStyleSheet(QStringLiteral("color: %1;").arg(periodColor(task.period)));

    m_starButton = makeIconButton(task.starred ? QStringLiteral("★") : QStringLiteral("☆"), QStringLiteral("starButton"));
    m_starButton->setFixedSize(34, 34);
    connect(m_starButton, &QToolButton::clicked, this, [this] { emit starredChanged(m_task.id); });

    m_deleteButton = makeIconButton(QStringLiteral("×"), QStringLiteral("deleteButton"));
    m_deleteButton->setFixedSize(34, 34);
    connect(m_deleteButton, &QToolButton::clicked, this, [this] { emit deleteRequested(m_task.id); });

    layout->addWidget(m_doneButton);
    layout->addWidget(m_title, 1);
    layout->addWidget(m_period);
    layout->addStretch();
    layout->addWidget(m_starButton);
    layout->addWidget(m_deleteButton);
}

void TaskRow::setFocused(bool focused)
{
    setProperty("focused", focused);
    repolish(this);
}

void TaskRow::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        emit selected(m_task.id);
    }
    QFrame::mousePressEvent(event);
}

CompletedRow::CompletedRow(const Task &task, QWidget *parent)
    : QFrame(parent)
    , m_taskId(task.id)
{
    setObjectName(QStringLiteral("completedRow"));
    setAttribute(Qt::WA_StyledBackground, true);
    setCursor(Qt::PointingHandCursor);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 4, 0, 4);
    layout->setSpacing(12);

    auto *check = new QLabel(QStringLiteral("✓"));
    check->setObjectName(QStringLiteral("completedCheck"));
    check->setAlignment(Qt::AlignCenter);
    check->setFixedSize(28, 28);

    auto *title = new QLabel(task.title);
    title->setObjectName(QStringLiteral("completedTaskTitle"));
    title->setWordWrap(true);

    auto *time = new QLabel(task.completedAt.isValid()
        ? task.completedAt.time().toString(QStringLiteral("HH:mm"))
        : QStringLiteral("--:--"));
    time->setObjectName(QStringLiteral("completedTime"));

    auto *deleteButton = makeIconButton(QStringLiteral("×"), QStringLiteral("deleteButton"));
    deleteButton->setFixedSize(28, 28);
    connect(deleteButton, &QToolButton::clicked, this, [this] { emit deleteRequested(m_taskId); });

    layout->addWidget(check);
    layout->addWidget(title, 1);
    layout->addWidget(time);
    layout->addWidget(deleteButton);
}

void CompletedRow::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        emit restoreRequested(m_taskId);
    }
    QFrame::mousePressEvent(event);
}

TodayOneWindow::TodayOneWindow(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle(QStringLiteral("TodayOne"));
    setWindowFlags(Qt::FramelessWindowHint | Qt::Window);
    setAttribute(Qt::WA_TranslucentBackground, true);
    setAttribute(Qt::WA_StyledBackground, true);
    resize(1380, 780);
    setMinimumSize(1060, 680);

    loadTasks();
    seedTasksIfEmpty();
    buildUi();
    applyStyle();
    refresh();

    connect(&m_timer, &QTimer::timeout, this, &TodayOneWindow::updateFocusTimer);
}

void TodayOneWindow::buildUi()
{
    auto *root = new QHBoxLayout(this);
    root->setContentsMargins(26, 26, 26, 26);
    root->setSpacing(28);

    auto *leftPanel = makeCard(QStringLiteral("leftPanel"));
    addShadow(leftPanel, 40, 18, QColor(122, 132, 156, 45));
    auto *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(36, 24, 36, 24);
    leftLayout->setSpacing(22);

    auto *titleBar = new QHBoxLayout;
    titleBar->setContentsMargins(0, 0, 0, 0);
    titleBar->setSpacing(14);

    auto *brand = new QLabel(QStringLiteral("Today One"));
    brand->setObjectName(QStringLiteral("brandLabel"));

    auto *minimize = makeIconButton(QStringLiteral("−"), QStringLiteral("windowButton"));
    auto *maximize = makeIconButton(QStringLiteral("□"), QStringLiteral("windowButton"));
    auto *close = makeIconButton(QStringLiteral("×"), QStringLiteral("closeButton"));
    minimize->setFixedSize(42, 34);
    maximize->setFixedSize(42, 34);
    close->setFixedSize(42, 34);
    connect(minimize, &QToolButton::clicked, this, &QWidget::showMinimized);
    connect(maximize, &QToolButton::clicked, this, [this] {
        isMaximized() ? showNormal() : showMaximized();
    });
    connect(close, &QToolButton::clicked, this, &QWidget::close);

    titleBar->addWidget(brand);
    titleBar->addStretch();
    titleBar->addWidget(minimize);
    titleBar->addWidget(maximize);
    titleBar->addWidget(close);
    leftLayout->addLayout(titleBar);

    auto *hero = new QHBoxLayout;
    hero->setContentsMargins(8, 18, 18, 6);
    hero->setSpacing(24);

    auto *heroTexts = new QVBoxLayout;
    heroTexts->setSpacing(16);
    auto *headline = new QLabel(QStringLiteral("今天，\n先完成一件重要的事吧"));
    headline->setObjectName(QStringLiteral("headline"));
    headline->setWordWrap(true);
    m_dateLabel = new QLabel;
    m_dateLabel->setObjectName(QStringLiteral("dateLabel"));
    heroTexts->addWidget(headline);
    heroTexts->addWidget(m_dateLabel);

    auto *sun = new SunriseIcon;

    hero->addLayout(heroTexts, 1);
    hero->addWidget(sun, 0, Qt::AlignVCenter);
    leftLayout->addLayout(hero);

    auto *taskCard = makeCard(QStringLiteral("taskCard"));
    addShadow(taskCard, 36, 16, QColor(118, 128, 150, 26));
    auto *taskCardLayout = new QVBoxLayout(taskCard);
    taskCardLayout->setContentsMargins(28, 26, 28, 26);
    taskCardLayout->setSpacing(0);

    auto *inputLayout = new QHBoxLayout;
    inputLayout->setContentsMargins(0, 0, 0, 22);
    inputLayout->setSpacing(16);

    auto *plus = makeIconButton(QStringLiteral("+"), QStringLiteral("addCircleButton"));
    plus->setFixedSize(46, 46);
    connect(plus, &QToolButton::clicked, this, &TodayOneWindow::addTask);

    m_input = new QLineEdit;
    m_input->setObjectName(QStringLiteral("taskInput"));
    m_input->setPlaceholderText(QStringLiteral("接下来想做什么？"));
    connect(m_input, &QLineEdit::returnPressed, this, &TodayOneWindow::addTask);

    auto *quick = new QLabel(QStringLiteral("快速添加"));
    quick->setObjectName(QStringLiteral("quickLabel"));

    auto *enter = new QLabel(QStringLiteral("Enter"));
    enter->setObjectName(QStringLiteral("keyLabel"));

    inputLayout->addWidget(plus);
    inputLayout->addWidget(m_input, 1);
    inputLayout->addWidget(quick);
    inputLayout->addWidget(enter);
    taskCardLayout->addLayout(inputLayout);

    auto *divider = new QFrame;
    divider->setObjectName(QStringLiteral("divider"));
    divider->setFrameShape(QFrame::HLine);
    taskCardLayout->addWidget(divider);

    m_taskListLayout = new QVBoxLayout;
    m_taskListLayout->setContentsMargins(0, 8, 0, 0);
    m_taskListLayout->setSpacing(0);

    auto *taskListContent = new QWidget;
    taskListContent->setObjectName(QStringLiteral("taskListContent"));
    taskListContent->setLayout(m_taskListLayout);

    auto *taskScroll = new QScrollArea;
    taskScroll->setObjectName(QStringLiteral("taskScroll"));
    taskScroll->setWidgetResizable(true);
    taskScroll->setFrameShape(QFrame::NoFrame);
    taskScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    taskScroll->setWidget(taskListContent);
    taskCardLayout->addWidget(taskScroll, 1);
    leftLayout->addWidget(taskCard, 1);

    auto *footer = new QHBoxLayout;
    footer->setContentsMargins(8, 2, 8, 0);
    footer->setSpacing(20);

    auto *plant = new QLabel(QStringLiteral("♧"));
    plant->setObjectName(QStringLiteral("plantLabel"));
    plant->setAlignment(Qt::AlignCenter);
    plant->setFixedSize(66, 66);

    auto *progressTexts = new QVBoxLayout;
    progressTexts->setSpacing(4);
    m_progressTitle = new QLabel;
    m_progressTitle->setObjectName(QStringLiteral("progressTitle"));
    m_progressSubtitle = new QLabel;
    m_progressSubtitle->setObjectName(QStringLiteral("progressSubtitle"));
    progressTexts->addWidget(m_progressTitle);
    progressTexts->addWidget(m_progressSubtitle);

    footer->addWidget(plant);
    footer->addLayout(progressTexts);
    footer->addStretch();
    leftLayout->addLayout(footer);

    auto *rightColumn = new QVBoxLayout;
    rightColumn->setContentsMargins(0, 34, 0, 0);
    rightColumn->setSpacing(24);

    auto *focusCard = makeCard(QStringLiteral("sideCard"));
    addShadow(focusCard, 34, 16, QColor(118, 128, 150, 36));
    auto *focusLayout = new QVBoxLayout(focusCard);
    focusLayout->setContentsMargins(30, 28, 30, 26);
    focusLayout->setSpacing(18);

    auto *focusTop = new QHBoxLayout;
    auto *focusTag = new QLabel(QStringLiteral("🌱  正在专注"));
    focusTag->setObjectName(QStringLiteral("focusTag"));
    focusTop->addWidget(focusTag);
    focusTop->addStretch();
    focusLayout->addLayout(focusTop);

    m_focusTitle = new QLabel;
    m_focusTitle->setObjectName(QStringLiteral("focusTitle"));
    m_focusTitle->setWordWrap(true);
    m_focusStatus = new QLabel;
    m_focusStatus->setObjectName(QStringLiteral("focusStatus"));

    focusLayout->addWidget(m_focusTitle);
    focusLayout->addWidget(m_focusStatus);
    m_focusRing = new ProgressRing;
    connect(m_focusRing, &ProgressRing::clicked, this, &TodayOneWindow::toggleFocus);
    focusLayout->addWidget(m_focusRing, 0, Qt::AlignHCenter);

    m_focusButton = new QPushButton;
    m_focusButton->setObjectName(QStringLiteral("focusButton"));
    m_focusButton->setCursor(Qt::PointingHandCursor);
    connect(m_focusButton, &QPushButton::clicked, this, &TodayOneWindow::toggleFocus);
    focusLayout->addWidget(m_focusButton);

    auto *completedCard = makeCard(QStringLiteral("sideCard"));
    addShadow(completedCard, 30, 14, QColor(118, 128, 150, 30));
    auto *completedLayout = new QVBoxLayout(completedCard);
    completedLayout->setContentsMargins(30, 28, 30, 26);
    completedLayout->setSpacing(18);

    auto *completedTop = new QHBoxLayout;
    m_completedTitle = new QLabel;
    m_completedTitle->setObjectName(QStringLiteral("completedTitle"));
    completedTop->addWidget(m_completedTitle);
    completedTop->addStretch();
    completedLayout->addLayout(completedTop);

    m_completedListLayout = new QVBoxLayout;
    m_completedListLayout->setContentsMargins(0, 0, 0, 0);
    m_completedListLayout->setSpacing(8);

    auto *completedListContent = new QWidget;
    completedListContent->setObjectName(QStringLiteral("completedListContent"));
    completedListContent->setLayout(m_completedListLayout);

    auto *completedScroll = new QScrollArea;
    completedScroll->setObjectName(QStringLiteral("completedScroll"));
    completedScroll->setWidgetResizable(true);
    completedScroll->setFrameShape(QFrame::NoFrame);
    completedScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    completedScroll->setMinimumHeight(120);
    completedScroll->setMaximumHeight(176);
    completedScroll->setWidget(completedListContent);
    completedLayout->addWidget(completedScroll);

    auto *cheer = new QLabel(QStringLiteral("😊  很棒！继续保持  💪"));
    cheer->setObjectName(QStringLiteral("cheerLabel"));
    cheer->setAlignment(Qt::AlignCenter);
    completedLayout->addWidget(cheer);

    auto *quoteCard = makeCard(QStringLiteral("quoteCard"));
    addShadow(quoteCard, 28, 12, QColor(118, 128, 150, 24));
    auto *quoteLayout = new QVBoxLayout(quoteCard);
    quoteLayout->setContentsMargins(30, 24, 30, 24);
    quoteLayout->setSpacing(10);
    auto *quote = new QLabel(QStringLiteral("“  进度不重要，方向才重要。"));
    quote->setObjectName(QStringLiteral("quoteText"));
    auto *quoteBy = new QLabel(QStringLiteral("— 你已走在正确的路上  🌱"));
    quoteBy->setObjectName(QStringLiteral("quoteBy"));
    quoteBy->setAlignment(Qt::AlignRight);
    quoteLayout->addWidget(quote);
    quoteLayout->addWidget(quoteBy);

    rightColumn->addWidget(focusCard);
    rightColumn->addWidget(completedCard);
    rightColumn->addWidget(quoteCard);
    rightColumn->addStretch();

    root->addWidget(leftPanel, 1);
    root->addLayout(rightColumn);
    rightColumn->setStretch(0, 0);
    rightColumn->setStretch(1, 0);
    rightColumn->setStretch(2, 0);
}

void TodayOneWindow::applyStyle()
{
    setStyleSheet(QStringLiteral(R"(
        QWidget {
            color: #101828;
            font-family: "Microsoft YaHei UI", "Segoe UI";
            font-size: 16px;
        }
        TodayOneWindow {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                stop:0 #E9D59B, stop:0.42 #F5F5F3, stop:1 #D9E7FF);
        }
        #leftPanel, #sideCard, #quoteCard {
            background-color: rgba(255, 255, 255, 225);
            border: 1px solid rgba(255, 255, 255, 150);
            border-radius: 24px;
        }
        #taskCard {
            background-color: rgba(255, 255, 255, 205);
            border: 1px solid rgba(255, 255, 255, 160);
            border-radius: 20px;
        }
        #taskScroll, #completedScroll, #taskListContent, #completedListContent {
            background: transparent;
            border: none;
        }
        QScrollBar:vertical {
            background: transparent;
            width: 8px;
            margin: 6px 0 6px 0;
        }
        QScrollBar::handle:vertical {
            background: rgba(102, 112, 133, 52);
            border-radius: 4px;
            min-height: 28px;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0;
            background: transparent;
        }
        QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
            background: transparent;
        }
        #brandLabel {
            font-family: "Segoe Print", "Comic Sans MS", "Microsoft YaHei UI";
            font-size: 23px;
            color: #182235;
            font-weight: 600;
        }
        #headline {
            font-family: "KaiTi", "STKaiti", "Microsoft YaHei UI";
            font-size: 42px;
            line-height: 1.32;
            color: #111C31;
            font-weight: 600;
        }
        #dateLabel {
            font-size: 19px;
        }
        #dateLabel, #progressSubtitle, #quickLabel, #focusStatus, #completedTime {
            color: #667085;
        }
        #windowButton, #closeButton, #starButton {
            background: transparent;
            border: none;
            color: #111827;
            font-size: 24px;
        }
        #windowButton:hover {
            background: rgba(15, 23, 42, 18);
            border-radius: 8px;
        }
        #closeButton:hover {
            background: rgba(255, 92, 92, 34);
            border-radius: 8px;
        }
        #addCircleButton {
            background: #EEF0F4;
            border: none;
            border-radius: 23px;
            color: #4B5563;
            font-size: 27px;
        }
        #addCircleButton:hover {
            background: #E1E5EC;
        }
        #taskInput {
            border: none;
            background: transparent;
            color: #101828;
            font-size: 20px;
            padding: 8px 0;
        }
        #taskInput::placeholder {
            color: #8C93A3;
        }
        #keyLabel {
            background: #F0F1F5;
            border-radius: 10px;
            color: #6B7280;
            padding: 7px 12px;
        }
        #divider {
            color: rgba(107, 114, 128, 45);
            background: rgba(107, 114, 128, 45);
            max-height: 1px;
        }
        #taskRow {
            min-height: 70px;
            border-bottom: 1px solid rgba(107, 114, 128, 36);
            background: transparent;
        }
        #taskRow[focused="true"] {
            background: rgba(91, 176, 83, 18);
            border-radius: 14px;
            border-bottom: 1px solid rgba(91, 176, 83, 50);
        }
        #taskTitle {
            font-size: 21px;
            color: #111111;
            font-weight: 500;
        }
        #periodLabel {
            font-size: 17px;
            font-weight: 600;
        }
        #doneButton {
            background: transparent;
            border: 2px solid #4B5565;
            border-radius: 17px;
        }
        #doneButton:hover {
            border-color: #65B75D;
            background: rgba(101, 183, 93, 16);
        }
        #starButton {
            color: #9AA3B2;
            font-size: 28px;
        }
        #starButton:hover {
            color: #F1B32B;
        }
        #deleteButton {
            background: transparent;
            border: none;
            border-radius: 17px;
            color: #B4BBC8;
            font-size: 24px;
        }
        #deleteButton:hover {
            background: rgba(255, 92, 92, 24);
            color: #D14343;
        }
        #plantLabel {
            color: #8A7C51;
            font-size: 46px;
        }
        #progressTitle {
            font-size: 18px;
            color: #111827;
            font-weight: 500;
        }
        #focusTag {
            color: #43A047;
            font-size: 17px;
            font-weight: 600;
        }
        #focusTitle {
            color: #111111;
            font-size: 24px;
            font-weight: 700;
        }
        #focusButton {
            background: rgba(255, 255, 255, 150);
            border: 1px solid rgba(133, 190, 124, 100);
            border-radius: 18px;
            color: #43A047;
            padding: 10px 22px;
            font-size: 17px;
            font-weight: 600;
        }
        #focusButton:hover {
            background: rgba(98, 184, 90, 24);
        }
        #completedTitle {
            font-size: 18px;
            color: #111111;
            font-weight: 700;
        }
        #completedRow {
            background: transparent;
            border-radius: 10px;
        }
        #completedRow:hover {
            background: rgba(139, 111, 232, 14);
        }
        #completedCheck {
            background: #8B6FE8;
            color: white;
            border-radius: 14px;
            font-size: 18px;
            font-weight: 700;
        }
        #completedTaskTitle {
            color: #697083;
            font-size: 16px;
            text-decoration: line-through;
        }
        #cheerLabel {
            color: #6D53DC;
            font-size: 16px;
            margin-top: 8px;
        }
        #quoteText {
            color: #101828;
            font-size: 19px;
            font-weight: 600;
        }
        #quoteBy {
            color: #667085;
            font-size: 16px;
        }
    )"));
}

void TodayOneWindow::loadTasks()
{
    QSettings settings;
    const bool initialized = settings.value(QStringLiteral("initialized"), false).toBool();
    const QString todayKey = QDate::currentDate().toString(Qt::ISODate);
    const QString storedDate = settings.value(QStringLiteral("taskDate")).toString();
    if (initialized && storedDate != todayKey) {
        m_tasks.clear();
        m_focusTaskId.clear();
        return;
    }

    const int count = settings.beginReadArray(QStringLiteral("tasks"));
    m_tasks.clear();
    m_tasks.reserve(count);

    for (int i = 0; i < count; ++i) {
        settings.setArrayIndex(i);
        Task task;
        task.id = settings.value(QStringLiteral("id")).toString();
        task.title = settings.value(QStringLiteral("title")).toString();
        task.period = static_cast<TaskPeriod>(settings.value(QStringLiteral("period"), 0).toInt());
        task.done = settings.value(QStringLiteral("done"), false).toBool();
        task.starred = settings.value(QStringLiteral("starred"), false).toBool();
        task.completedAt = settings.value(QStringLiteral("completedAt")).toDateTime();
        if (!task.id.isEmpty() && !task.title.trimmed().isEmpty()) {
            m_tasks.push_back(task);
        }
    }
    settings.endArray();

    m_focusTaskId = settings.value(QStringLiteral("focusTaskId")).toString();
}

void TodayOneWindow::saveTasks() const
{
    QSettings settings;
    settings.setValue(QStringLiteral("initialized"), true);
    settings.setValue(QStringLiteral("taskDate"), QDate::currentDate().toString(Qt::ISODate));
    settings.beginWriteArray(QStringLiteral("tasks"));
    for (int i = 0; i < m_tasks.size(); ++i) {
        settings.setArrayIndex(i);
        const Task &task = m_tasks.at(i);
        settings.setValue(QStringLiteral("id"), task.id);
        settings.setValue(QStringLiteral("title"), task.title);
        settings.setValue(QStringLiteral("period"), static_cast<int>(task.period));
        settings.setValue(QStringLiteral("done"), task.done);
        settings.setValue(QStringLiteral("starred"), task.starred);
        settings.setValue(QStringLiteral("completedAt"), task.completedAt);
    }
    settings.endArray();
    settings.setValue(QStringLiteral("focusTaskId"), m_focusTaskId);
}

void TodayOneWindow::seedTasksIfEmpty()
{
    if (!m_tasks.isEmpty()) {
        return;
    }

    QSettings settings;
    if (settings.value(QStringLiteral("initialized"), false).toBool()) {
        return;
    }

    m_tasks = {
        { QUuid::createUuid().toString(QUuid::WithoutBraces), QStringLiteral("修复登录问题"), TaskPeriod::Morning, false, false, {} },
        { QUuid::createUuid().toString(QUuid::WithoutBraces), QStringLiteral("投递 Tesla 简历"), TaskPeriod::Afternoon, false, false, {} },
        { QUuid::createUuid().toString(QUuid::WithoutBraces), QStringLiteral("健身 30 分钟"), TaskPeriod::Evening, false, false, {} },
        { QUuid::createUuid().toString(QUuid::WithoutBraces), QStringLiteral("整理需求文档"), TaskPeriod::Morning, true, false, QDateTime(QDate::currentDate(), QTime(9, 15)) },
        { QUuid::createUuid().toString(QUuid::WithoutBraces), QStringLiteral("回复客户邮件"), TaskPeriod::Morning, true, false, QDateTime(QDate::currentDate(), QTime(11, 30)) }
    };
    m_focusTaskId = m_tasks.first().id;
    saveTasks();
}

void TodayOneWindow::refresh()
{
    m_dateLabel->setText(todayText());
    refreshTasks();
    refreshCompleted();
    refreshProgress();
    refreshFocus();
}

void TodayOneWindow::refreshTasks()
{
    clearLayout(m_taskListLayout);

    int pendingCount = 0;
    for (const Task &task : m_tasks) {
        if (task.done) {
            continue;
        }
        ++pendingCount;
        auto *row = new TaskRow(task);
        row->setFocused(task.id == m_focusTaskId);
        connect(row, &TaskRow::toggled, this, &TodayOneWindow::toggleTask);
        connect(row, &TaskRow::selected, this, &TodayOneWindow::selectTask);
        connect(row, &TaskRow::starredChanged, this, &TodayOneWindow::toggleStar);
        connect(row, &TaskRow::deleteRequested, this, &TodayOneWindow::deleteTask);
        m_taskListLayout->addWidget(row);
    }

    if (pendingCount == 0) {
        auto *empty = new QLabel(QStringLiteral("今天的任务已经清空，给自己留一点呼吸的空间。"));
        empty->setObjectName(QStringLiteral("progressSubtitle"));
        empty->setAlignment(Qt::AlignCenter);
        empty->setMinimumHeight(140);
        m_taskListLayout->addWidget(empty);
    }
}

void TodayOneWindow::refreshCompleted()
{
    clearLayout(m_completedListLayout);

    int completedCount = 0;
    for (const Task &task : m_tasks) {
        if (!task.done) {
            continue;
        }
        ++completedCount;
        auto *row = new CompletedRow(task);
        connect(row, &CompletedRow::restoreRequested, this, &TodayOneWindow::toggleTask);
        connect(row, &CompletedRow::deleteRequested, this, &TodayOneWindow::deleteTask);
        m_completedListLayout->addWidget(row);
    }

    if (completedCount == 0) {
        auto *empty = new QLabel(QStringLiteral("完成后会出现在这里"));
        empty->setObjectName(QStringLiteral("progressSubtitle"));
        empty->setAlignment(Qt::AlignCenter);
        empty->setMinimumHeight(64);
        m_completedListLayout->addWidget(empty);
    }

    m_completedTitle->setText(QStringLiteral("今天已完成  %1").arg(completedCount));
}

void TodayOneWindow::refreshProgress()
{
    int done = 0;
    for (const Task &task : m_tasks) {
        if (task.done) {
            ++done;
        }
    }

    m_progressTitle->setText(QStringLiteral("%1 / %2 已完成").arg(done).arg(m_tasks.size()));

    QString subtitle = QStringLiteral("慢慢来，也会很棒  ✨");
    if (!m_tasks.isEmpty() && done == m_tasks.size()) {
        subtitle = QStringLiteral("今天收工，完成得漂亮。");
    } else if (done > 0) {
        subtitle = QStringLiteral("已经开始推进了，保持节奏。");
    }
    m_progressSubtitle->setText(subtitle);
}

void TodayOneWindow::refreshFocus()
{
    Task *focusTask = taskById(m_focusTaskId);
    if (!focusTask || focusTask->done) {
        m_focusTaskId.clear();
        for (const Task &task : m_tasks) {
            if (!task.done) {
                m_focusTaskId = task.id;
                focusTask = taskById(m_focusTaskId);
                break;
            }
        }
    }

    const QString title = focusTask ? focusTask->title : QStringLiteral("选择一个任务开始");
    m_focusTitle->setText(title);

    const int minutes = m_focusSeconds / 60;
    const int seconds = m_focusSeconds % 60;
    if (m_focusRunning) {
        m_focusStatus->setText(QStringLiteral("专注中 · %1:%2")
            .arg(minutes, 2, 10, QLatin1Char('0'))
            .arg(seconds, 2, 10, QLatin1Char('0')));
        m_focusButton->setText(QStringLiteral("结束专注"));
    } else {
        m_focusStatus->setText(m_focusSeconds > 0
            ? QStringLiteral("已专注 · %1 分钟").arg(qMax(1, minutes))
            : QStringLiteral("准备好后开始 25 分钟"));
        m_focusButton->setText(QStringLiteral("开始专注"));
    }

    m_focusRing->setRunning(m_focusRunning);
    m_focusRing->setProgress(m_focusSeconds / static_cast<qreal>(kFocusSessionSeconds));
    saveTasks();
}

void TodayOneWindow::addTask()
{
    const QString title = m_input->text().trimmed();
    if (title.isEmpty()) {
        m_input->setFocus();
        return;
    }

    Task task;
    task.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    task.title = title;
    task.period = currentPeriod();
    m_tasks.push_front(task);

    if (m_focusTaskId.isEmpty()) {
        m_focusTaskId = task.id;
    }

    m_input->clear();
    saveTasks();
    refresh();
}

void TodayOneWindow::toggleTask(const QString &id)
{
    Task *task = taskById(id);
    if (!task) {
        return;
    }

    task->done = !task->done;
    task->completedAt = task->done ? QDateTime::currentDateTime() : QDateTime();
    if (task->done && task->id == m_focusTaskId) {
        m_focusRunning = false;
        m_timer.stop();
        m_focusSeconds = 0;
    }

    saveTasks();
    refresh();
}

void TodayOneWindow::selectTask(const QString &id)
{
    const Task *task = taskById(id);
    if (!task || task->done) {
        return;
    }

    if (m_focusTaskId != id) {
        m_focusRunning = false;
        m_timer.stop();
        m_focusSeconds = 0;
    }
    m_focusTaskId = id;
    saveTasks();
    refresh();
}

void TodayOneWindow::toggleStar(const QString &id)
{
    Task *task = taskById(id);
    if (!task) {
        return;
    }
    task->starred = !task->starred;
    saveTasks();
    refresh();
}

void TodayOneWindow::deleteTask(const QString &id)
{
    for (int i = 0; i < m_tasks.size(); ++i) {
        if (m_tasks.at(i).id != id) {
            continue;
        }

        if (m_focusTaskId == id) {
            m_focusTaskId.clear();
            m_focusRunning = false;
            m_focusSeconds = 0;
            m_timer.stop();
        }

        m_tasks.removeAt(i);
        saveTasks();
        refresh();
        return;
    }
}

void TodayOneWindow::toggleFocus()
{
    if (m_focusTaskId.isEmpty()) {
        refreshFocus();
    }

    const Task *task = taskById(m_focusTaskId);
    if (!task || task->done) {
        return;
    }

    m_focusRunning = !m_focusRunning;
    if (m_focusRunning) {
        m_timer.start(1000);
    } else {
        m_timer.stop();
    }
    refreshFocus();
}

void TodayOneWindow::updateFocusTimer()
{
    if (!m_focusRunning) {
        return;
    }

    ++m_focusSeconds;
    if (m_focusSeconds >= kFocusSessionSeconds) {
        m_focusRunning = false;
        m_timer.stop();
    }
    refreshFocus();
}

void TodayOneWindow::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && event->pos().y() < 88) {
        m_dragging = true;
        m_dragStart = event->globalPos();
        m_windowStart = frameGeometry().topLeft();
    }
    QWidget::mousePressEvent(event);
}

void TodayOneWindow::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragging && !isMaximized()) {
        move(m_windowStart + event->globalPos() - m_dragStart);
    }
    QWidget::mouseMoveEvent(event);
}

void TodayOneWindow::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragging = false;
    }
    QWidget::mouseReleaseEvent(event);
}

void TodayOneWindow::clearLayout(QLayout *layout)
{
    while (QLayoutItem *item = layout->takeAt(0)) {
        if (QWidget *widget = item->widget()) {
            widget->deleteLater();
        }
        if (QLayout *childLayout = item->layout()) {
            clearLayout(childLayout);
        }
        delete item;
    }
}

Task *TodayOneWindow::taskById(const QString &id)
{
    for (Task &task : m_tasks) {
        if (task.id == id) {
            return &task;
        }
    }
    return nullptr;
}

const Task *TodayOneWindow::taskById(const QString &id) const
{
    for (const Task &task : m_tasks) {
        if (task.id == id) {
            return &task;
        }
    }
    return nullptr;
}

TaskPeriod TodayOneWindow::currentPeriod() const
{
    const int hour = QTime::currentTime().hour();
    if (hour < 12) {
        return TaskPeriod::Morning;
    }
    if (hour < 18) {
        return TaskPeriod::Afternoon;
    }
    return TaskPeriod::Evening;
}

QString TodayOneWindow::todayText() const
{
    const QDate today = QDate::currentDate();
    const QStringList weekdays = {
        QStringLiteral("星期一"),
        QStringLiteral("星期二"),
        QStringLiteral("星期三"),
        QStringLiteral("星期四"),
        QStringLiteral("星期五"),
        QStringLiteral("星期六"),
        QStringLiteral("星期日")
    };
    return QStringLiteral("%1月 %2日    %3    今日计划")
        .arg(today.month())
        .arg(today.day())
        .arg(weekdays.at(today.dayOfWeek() - 1));
}

void TodayOneWindow::addShadow(QWidget *widget, int blur, int y, const QColor &color)
{
    auto *shadow = new QGraphicsDropShadowEffect(widget);
    shadow->setBlurRadius(blur);
    shadow->setOffset(0, y);
    shadow->setColor(color);
    widget->setGraphicsEffect(shadow);
}
