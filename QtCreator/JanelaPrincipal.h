// JanelaPrincipal.h: a tela do sistema

#ifndef JANELAPRINCIPAL_H
#define JANELAPRINCIPAL_H

#include <QMainWindow>
#include "Biblioteca.h"

class QComboBox;
class QLineEdit;
class QSpinBox;
class QLabel;
class QTableWidget;

class JanelaPrincipal : public QMainWindow {
    Q_OBJECT

public:
    explicit JanelaPrincipal(QWidget* parent = nullptr);
    ~JanelaPrincipal() override;

private slots:
    void Adicionar();
    void Remover();
    void Emprestar();
    void TrocarTipo();
    void Filtrar();

private:
    void AtualizarTabela();
    int LinhaSelecionada() const;

    Biblioteca biblioteca;
    QString arquivo = "acervo.txt";

    // campos do formulario
    QComboBox* tipo;
    QLineEdit* titulo;
    QLineEdit* autor;
    QSpinBox* ano;
    QSpinBox* extra;
    QLabel* rotuloExtra;
    QLineEdit* busca;
    QTableWidget* tabela;
    QLabel* resumo;
};

#endif
