// SqzService.cpp
#include "SqzService.h"
#include "SqzApplication.h"
#include <QApplication>
#include "SqzViewOps.h"
namespace Sqz {

SqzService::SqzService(QObject* parent) : QObject(parent)
{

}

SqzService::~SqzService()
{

}

// ---------- 通用单例操作 ----------

void SqzService::OpenView(const QString& className)             { SqzViewOps::OpenView(className); }
void SqzService::CloseView(const QString& className)           { SqzViewOps::CloseView(className); }
void SqzService::ShowView(const QString &className)              { SqzViewOps::ShowView(className); }
void SqzService::HideView(const QString &className)              { SqzViewOps::HideView(className); }
void SqzService::CloseViewLater(const QString& className)      { SqzViewOps::CloseViewLater(className); }
void SqzService::RestartView(const QString& className)         { SqzViewOps::RestartView(className); }
bool SqzService::HasView(const QString& className) const        { return SqzViewOps::HasView(className); }


void SqzService::OpenService(const QString& className) {
    SqzApp->OpenService(className);
}

void SqzService::CloseService(const QString& className) {
    SqzApp->CloseService(className);
}

void SqzService::CloseServiceLater(const QString& className) {
    SqzApp->CloseServiceLater(className);
}

void SqzService::RestartService(const QString& className) {
    SqzApp->RestartService(className);
}

bool SqzService::HasService(const QString& className) const {
    return  SqzApp->HasObject(className);
}

}
