#pragma once

#include <QDateTime>
#include <QString>

enum class TaskPeriod {
    Morning = 0,
    Afternoon = 1,
    Evening = 2
};

struct Task {
    QString id;
    QString title;
    TaskPeriod period = TaskPeriod::Morning;
    bool done = false;
    bool starred = false;
    QDateTime completedAt;
};

inline QString periodName(TaskPeriod period)
{
    switch (period) {
    case TaskPeriod::Morning:
        return QStringLiteral("上午");
    case TaskPeriod::Afternoon:
        return QStringLiteral("下午");
    case TaskPeriod::Evening:
        return QStringLiteral("晚上");
    }
    return QStringLiteral("上午");
}

inline QString periodIcon(TaskPeriod period)
{
    switch (period) {
    case TaskPeriod::Morning:
        return QStringLiteral("☼");
    case TaskPeriod::Afternoon:
        return QStringLiteral("☼");
    case TaskPeriod::Evening:
        return QStringLiteral("☾");
    }
    return QStringLiteral("☼");
}

inline QString periodColor(TaskPeriod period)
{
    switch (period) {
    case TaskPeriod::Morning:
        return QStringLiteral("#F6A313");
    case TaskPeriod::Afternoon:
        return QStringLiteral("#3478F6");
    case TaskPeriod::Evening:
        return QStringLiteral("#8B6FE8");
    }
    return QStringLiteral("#F6A313");
}
