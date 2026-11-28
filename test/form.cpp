#include "form.h"
#include "ui_form.h"
#include "SuperTableAll.h"
SQZ_REG(Form)
Form::Form(QWidget *parent) :
    SqzWidget(parent),
    ui(new Ui::Form)
{
    ui->setupUi(this);
    loginfo << "触发构造函数";
    QList<TableColumnConfig> headers = {
        {"Sender", "Sender", TableCellType::Text, 100},
        {"Typc", "Typc", TableCellType::Text, 100},
        {"Read state", "Read state", TableCellType::Text, 100},
        {"Reply state", "Reply state", TableCellType::Text, 100},
        {"Despatch T.", "Despatch T.", TableCellType::Text, 80},

    };

    ui->tableView ->setHeaders(headers);
    ui->tableView->setGlobalRowHeight(36);    // 行高36
    ui->tableView->setHeaderHeight(38);       // 表头高度
    ui->tableView->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ui->tableView->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    onInit();

    ui->tableView->setPageSize(3);
}

Form::~Form()
{
    loginfo << "触发析构函数";
    delete ui;
}

void Form::onInit()
{
    loginfo << "onInit";
    QList<TableRowData> rows;
    for(int i=0;i<15;i++){

        TableRowData row;
        row.set("Sender", i);
        row.set("Typc", "2");
        row.set("Read state", "3");
        row.set("Despatch T.", "4");

        rows.append(row);

    }
    ui->tableView->addRows(rows);
}

void Form::onClose()
{
    loginfo << "onClose";
}

void Form::on_pushButton_clicked()
{
    ui->tableView->goToNextPage();
}

void Form::on_pushButton_2_clicked()
{
    ui->tableView->goToPrevPage();
}
