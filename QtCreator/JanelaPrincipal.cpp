// JanelaPrincipal.cpp: monta a tela e responde aos botoes

#include "JanelaPrincipal.h"
#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QStatusBar>
#include <QTableWidget>
#include <QVBoxLayout>

JanelaPrincipal::JanelaPrincipal(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Sistema de Biblioteca");
    resize(980, 560);

    // formulario de cadastro (lado esquerdo)
    tipo = new QComboBox;
    tipo->addItems({ "Livro", "Revista" });
    titulo = new QLineEdit;
    autor = new QLineEdit;
    ano = new QSpinBox;
    ano->setRange(1500, 2100);
    ano->setValue(2024);
    extra = new QSpinBox;
    extra->setRange(1, 5000);
    extra->setValue(100);
    rotuloExtra = new QLabel("Paginas:");

    auto* form = new QFormLayout;
    form->addRow("Tipo:", tipo);
    form->addRow("Titulo:", titulo);
    form->addRow("Autor / Editora:", autor);
    form->addRow("Ano:", ano);
    form->addRow(rotuloExtra, extra);

    auto* botaoAdicionar = new QPushButton("Adicionar");
    auto* botaoRemover = new QPushButton("Remover selecionado");
    auto* botaoEmprestar = new QPushButton("Emprestar / Devolver");

    auto* caixa = new QGroupBox("Cadastro");
    auto* colunaEsq = new QVBoxLayout(caixa);
    colunaEsq->addLayout(form);
    colunaEsq->addWidget(botaoAdicionar);
    colunaEsq->addSpacing(12);
    colunaEsq->addWidget(botaoEmprestar);
    colunaEsq->addWidget(botaoRemover);
    colunaEsq->addStretch();
    caixa->setFixedWidth(320);

    // busca e tabela do acervo (lado direito)
    busca = new QLineEdit;
    busca->setPlaceholderText("Buscar por titulo ou autor...");
    tabela = new QTableWidget(0, 6);
    tabela->setHorizontalHeaderLabels({ "Tipo", "Titulo", "Autor / Editora", "Ano", "Detalhes", "Situacao" });
    tabela->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    tabela->setSelectionBehavior(QAbstractItemView::SelectRows);
    tabela->setSelectionMode(QAbstractItemView::SingleSelection);
    tabela->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tabela->verticalHeader()->hide();
    resumo = new QLabel;

    auto* colunaDir = new QVBoxLayout;
    colunaDir->addWidget(busca);
    colunaDir->addWidget(tabela);
    colunaDir->addWidget(resumo);

    auto* central = new QWidget;
    auto* principal = new QHBoxLayout(central);
    principal->addWidget(caixa);
    principal->addLayout(colunaDir);
    setCentralWidget(central);

    // liga os botoes aos metodos (sinais e slots)
    connect(botaoAdicionar, &QPushButton::clicked, this, &JanelaPrincipal::Adicionar);
    connect(botaoRemover, &QPushButton::clicked, this, &JanelaPrincipal::Remover);
    connect(botaoEmprestar, &QPushButton::clicked, this, &JanelaPrincipal::Emprestar);
    connect(tipo, &QComboBox::currentTextChanged, this, &JanelaPrincipal::TrocarTipo);
    connect(busca, &QLineEdit::textChanged, this, &JanelaPrincipal::Filtrar);

    biblioteca.Carregar(arquivo);   // abre o acervo salvo
    AtualizarTabela();
    statusBar()->showMessage("Pronto");
}

// salva tudo ao fechar
JanelaPrincipal::~JanelaPrincipal() {
    biblioteca.Salvar(arquivo);
}

void JanelaPrincipal::TrocarTipo() {
    rotuloExtra->setText(tipo->currentText() == "Livro" ? "Paginas:" : "Edicao:");
}

void JanelaPrincipal::Adicionar() {
    if (titulo->text().trimmed().isEmpty() || autor->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Atencao", "Preencha o titulo e o autor.");
        return;
    }
    // cria o objeto do tipo escolhido
    if (tipo->currentText() == "Livro")
        biblioteca.Adicionar(std::make_unique<Livro>(titulo->text(), autor->text(), ano->value(), extra->value()));
    else
        biblioteca.Adicionar(std::make_unique<Revista>(titulo->text(), autor->text(), ano->value(), extra->value()));
    titulo->clear();
    autor->clear();
    biblioteca.Salvar(arquivo);
    AtualizarTabela();
    statusBar()->showMessage("Item adicionado", 3000);
}

void JanelaPrincipal::Remover() {
    int i = LinhaSelecionada();
    if (i < 0) return;
    if (QMessageBox::question(this, "Remover", "Remover o item selecionado?") != QMessageBox::Yes) return;
    biblioteca.Remover(i);
    biblioteca.Salvar(arquivo);
    AtualizarTabela();
}

void JanelaPrincipal::Emprestar() {
    int i = LinhaSelecionada();
    if (i < 0) return;
    biblioteca.AlternarEmprestimo(i);
    biblioteca.Salvar(arquivo);
    AtualizarTabela();
}

// esconde as linhas que nao batem com a busca
void JanelaPrincipal::Filtrar() {
    QString texto = busca->text();
    for (int r = 0; r < tabela->rowCount(); r++) {
        bool bate = tabela->item(r, 1)->text().contains(texto, Qt::CaseInsensitive)
                 || tabela->item(r, 2)->text().contains(texto, Qt::CaseInsensitive);
        tabela->setRowHidden(r, !bate);
    }
}

// redesenha a tabela com o acervo
void JanelaPrincipal::AtualizarTabela() {
    tabela->setRowCount(biblioteca.Total());
    for (int r = 0; r < biblioteca.Total(); r++) {
        const Item* item = biblioteca.Get(r);
        QStringList valores = { item->Tipo(), item->GetTitulo(), item->GetAutor(), QString::number(item->GetAno()),
                                item->Detalhes(), item->EstaEmprestado() ? "Emprestado" : "Disponivel" };
        for (int c = 0; c < valores.size(); c++) tabela->setItem(r, c, new QTableWidgetItem(valores[c]));
        tabela->item(r, 5)->setForeground(item->EstaEmprestado() ? QColor(200, 60, 60) : QColor(30, 140, 60));
    }
    tabela->resizeColumnsToContents();   // ajusta a largura das colunas
    Filtrar();
    resumo->setText(QString("Total: %1 itens  |  Emprestados: %2  |  Disponiveis: %3")
                    .arg(biblioteca.Total()).arg(biblioteca.Emprestados()).arg(biblioteca.Total() - biblioteca.Emprestados()));
}

int JanelaPrincipal::LinhaSelecionada() const {
    int i = tabela->currentRow();
    if (i < 0) QMessageBox::information(const_cast<JanelaPrincipal*>(this), "Atencao", "Selecione um item na tabela.");
    return i;
}
