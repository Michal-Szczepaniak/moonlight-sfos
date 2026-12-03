#pragma once

#include <QObject>

class BoxArtManager : public QObject
{
    Q_OBJECT

public:
    explicit BoxArtManager(QObject *parent = nullptr);
};
