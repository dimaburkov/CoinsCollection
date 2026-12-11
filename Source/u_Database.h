//---------------------------------------------------------------------------
// Управление файлом БД SQLite: открытие/закрытие и миграции схемы.
//---------------------------------------------------------------------------
#ifndef u_DatabaseH
#define u_DatabaseH
//---------------------------------------------------------------------------
#include <System.hpp>
#include <FireDAC.Comp.Client.hpp>
//---------------------------------------------------------------------------
class TDatabase
{
public:
	// Актуальная версия схемы (PRAGMA user_version).
	static const int CurrentSchemaVersion = 17;

	explicit TDatabase(TFDConnection *AConnection);	// не владеет соединением
	~TDatabase();

	// Открыть БД по пути AFileName (файл создаётся, если его нет).
	void Open(const String &AFileName);
	void Close();
	bool IsOpen() const;

	// Привести схему к актуальной версии (PRAGMA user_version).
	void EnsureSchema();
	// Версия схемы в открытой БД.
	int  SchemaVersion() const;

	TFDConnection *Connection() const { return FConnection; }

	// Копия файла БД: <имя>.<ASuffix>.bak рядом с БД; вызывать вне транзакции.
	// Возвращает путь копии; не удалось — исключение.
	String Backup(const String &ASuffix);
	// Копия файла базы в AFile (соединение закрывается на время копирования; задача 21).
	void CopyTo(const String &AFile);

private:
	TFDConnection *FConnection;

	void MigrateTo1();
	void MigrateTo2();
	void MigrateTo3();
	void MigrateTo4();
	void MigrateTo5();
	void MigrateTo6();
	void MigrateTo7();
	void MigrateTo8();
	void MigrateTo9();
	void MigrateTo10();
	void MigrateTo11();
	void MigrateTo12();
	void MigrateTo13();
	void MigrateTo14();
	void MigrateTo15();
	void MigrateTo16();
	void MigrateTo17();
	void SeedReferenceData();
	void BackupBeforeMigration(int AVersion);
};
//---------------------------------------------------------------------------
// Транзакция на время жизни объекта: без Commit() — откат в деструкторе.
// Если транзакция уже открыта снаружи (например, пакетный импорт), своя не
// начинается — фиксацией и откатом управляет внешний код.
//---------------------------------------------------------------------------
class TDbTransaction
{
public:
	explicit TDbTransaction(TFDConnection *AConnection)
		: FConnection(AConnection),
		  FOwn(!AConnection->InTransaction),
		  FDone(false)
	{
		if (FOwn)
			FConnection->StartTransaction();
	}

	~TDbTransaction()
	{
		if (FOwn && !FDone)
		{
			try { FConnection->Rollback(); } catch (...) {}
		}
	}

	void Commit()
	{
		if (FOwn && !FDone)
			FConnection->Commit();
		FDone = true;
	}

private:
	TFDConnection *FConnection;
	bool           FOwn;
	bool           FDone;

	TDbTransaction(const TDbTransaction &);
	TDbTransaction &operator=(const TDbTransaction &);
};
//---------------------------------------------------------------------------
#endif
