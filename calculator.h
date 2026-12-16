#pragma once

#include <QMainWindow>
#include <QString>

class QLineEdit;
class QPushButton;

class Calculator : public QMainWindow
{
    Q_OBJECT

public:
    explicit Calculator(QWidget *parent = nullptr);

private:
    QLineEdit *display;

    void createUi();
    void addButton(const QString &text, int row, int column,
                   int rowSpan = 1, int columnSpan = 1);
    void handleButton(const QString &text);
    double evaluateExpression(const QString &expression);

private slots:
    void onButtonClicked();
};
