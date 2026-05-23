#pragma once

#include "Task.h"

#include <QFrame>
#include <QColor>
#include <QLabel>
#include <QLineEdit>
#include <QPoint>
#include <QPushButton>
#include <QSettings>
#include <QTimer>
#include <QToolButton>
#include <QVector>
#include <QWidget>

class QLayout;
class QVBoxLayout;

class SunriseIcon final : public QWidget {
    Q_OBJECT

public:
    explicit SunriseIcon(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
};

class ProgressRing final : public QWidget {
    Q_OBJECT

public:
    explicit ProgressRing(QWidget *parent = nullptr);
    void setProgress(qreal progress);
    void setRunning(bool running);

signals:
    void clicked();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    qreal m_progress = 0.0;
    bool m_running = false;
};

class TaskRow final : public QFrame {
    Q_OBJECT

public:
    explicit TaskRow(const Task &task, QWidget *parent = nullptr);
    void setFocused(bool focused);

signals:
    void toggled(const QString &id);
    void selected(const QString &id);
    void starredChanged(const QString &id);
    void deleteRequested(const QString &id);

protected:
    void mousePressEvent(QMouseEvent *event) override;

private:
    Task m_task;
    QLabel *m_title = nullptr;
    QLabel *m_period = nullptr;
    QToolButton *m_doneButton = nullptr;
    QToolButton *m_starButton = nullptr;
    QToolButton *m_deleteButton = nullptr;
};

class CompletedRow final : public QFrame {
    Q_OBJECT

public:
    explicit CompletedRow(const Task &task, QWidget *parent = nullptr);

signals:
    void restoreRequested(const QString &id);
    void deleteRequested(const QString &id);

protected:
    void mousePressEvent(QMouseEvent *event) override;

private:
    QString m_taskId;
};

class TodayOneWindow final : public QWidget {
    Q_OBJECT

public:
    explicit TodayOneWindow(QWidget *parent = nullptr);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private slots:
    void addTask();
    void toggleTask(const QString &id);
    void selectTask(const QString &id);
    void toggleStar(const QString &id);
    void deleteTask(const QString &id);
    void toggleFocus();
    void updateFocusTimer();

private:
    void buildUi();
    void applyStyle();
    void loadTasks();
    void saveTasks() const;
    void seedTasksIfEmpty();
    void refresh();
    void refreshTasks();
    void refreshCompleted();
    void refreshProgress();
    void refreshFocus();
    void clearLayout(QLayout *layout);
    Task *taskById(const QString &id);
    const Task *taskById(const QString &id) const;
    TaskPeriod currentPeriod() const;
    QString todayText() const;
    void addShadow(QWidget *widget, int blur, int y, const QColor &color);

    QVector<Task> m_tasks;
    QString m_focusTaskId;
    bool m_focusRunning = false;
    int m_focusSeconds = 0;
    bool m_dragging = false;
    QPoint m_dragStart;
    QPoint m_windowStart;

    QLineEdit *m_input = nullptr;
    QLabel *m_dateLabel = nullptr;
    QLabel *m_progressTitle = nullptr;
    QLabel *m_progressSubtitle = nullptr;
    QLabel *m_focusTitle = nullptr;
    QLabel *m_focusStatus = nullptr;
    QLabel *m_completedTitle = nullptr;
    QVBoxLayout *m_taskListLayout = nullptr;
    QVBoxLayout *m_completedListLayout = nullptr;
    ProgressRing *m_focusRing = nullptr;
    QPushButton *m_focusButton = nullptr;
    QTimer m_timer;
};
