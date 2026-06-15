#pragma once

#include <QWidget>
#include <QString>
#include <QVector>
#include "databasemanager.h"

class QVBoxLayout;
class QLabel;
class QPushButton;
class QScrollArea;

class NotesWidget : public QWidget
{
    Q_OBJECT

public:
    explicit NotesWidget(DatabaseManager *db, QWidget *parent = nullptr);

    void setUsername(const QString &username);

public slots:
    void loadNotes();

private slots:
    void exportToPdf();
    void clearAllNotes();
    void deleteSingleNote(int noteId);

private:
    DatabaseManager *m_db = nullptr;
    QString          m_username;

    QVBoxLayout     *m_notesContainerLayout = nullptr;
    QWidget         *m_notesContainerWidget = nullptr;
    QLabel          *m_emptyLabel           = nullptr;
};
