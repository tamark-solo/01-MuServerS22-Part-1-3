/* ===========================================================================
   09 - Additions for an EXISTING MuOnline database (original IGC schema)
   Run in: MuOnline. Re-runnable; it only adds or widens, no data is removed.
   Do not run 01..08 over such a database: they recreate procedures written for
   the schema of this folder. The plugin scripts SkinShop.sql and
   CoinExchange.sql (MuServer\Data\Plugins\LuaAPI\SQL Scripts) are run apart.
   =========================================================================== */
SET NOCOUNT ON;
SET XACT_ABORT ON;
SET ANSI_NULLS ON;
SET QUOTED_IDENTIFIER ON;
GO

/* DataServer Sprotocol.cpp, AutoCreateAccount: INSERT INTO MEMB_INFO (..., ServerCode) */
IF COL_LENGTH(N'dbo.MEMB_INFO', N'ServerCode') IS NULL
    ALTER TABLE dbo.MEMB_INFO ADD ServerCode INT NOT NULL CONSTRAINT DF_MEMB_INFO_ServerCode DEFAULT (0);
GO

/* The same INSERT writes 18 characters to sno__numb; the original column is CHAR(13) and refuses the row */
IF COL_LENGTH(N'dbo.MEMB_INFO', N'sno__numb') < 18
BEGIN
    BEGIN TRANSACTION;

    DECLARE @HasIndex BIT = 0;

    IF EXISTS (SELECT 1 FROM sys.indexes WHERE object_id = OBJECT_ID(N'dbo.MEMB_INFO') AND name = N'IX_MEMB_DETAIL')
    BEGIN
        SET @HasIndex = 1;
        DROP INDEX IX_MEMB_DETAIL ON dbo.MEMB_INFO;
    END

    ALTER TABLE dbo.MEMB_INFO ALTER COLUMN sno__numb CHAR(18) NOT NULL;

    IF @HasIndex = 1
        CREATE NONCLUSTERED INDEX IX_MEMB_DETAIL ON dbo.MEMB_INFO (sno__numb DESC, memb_name DESC);

    COMMIT TRANSACTION;
END
GO

/* ChatServer.cpp: LogMessagesToDatabase / MessageLogCleanerSaveLastDays (messages up to 1024 characters) */
IF OBJECT_ID(N'dbo.IGC_ChatServer_MessageLog', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_ChatServer_MessageLog
    (
        Id         BIGINT         IDENTITY(1,1) NOT NULL,
        RoomID     INT            NOT NULL CONSTRAINT DF_CSLog_Room DEFAULT (0),
        Sender     VARCHAR(10)    NOT NULL CONSTRAINT DF_CSLog_Sender DEFAULT (''),
        Receiver   VARCHAR(10)    NOT NULL CONSTRAINT DF_CSLog_Recv DEFAULT (''),
        Message    NVARCHAR(1024) NOT NULL CONSTRAINT DF_CSLog_Msg DEFAULT (N''),
        SentAt     DATETIME       NOT NULL CONSTRAINT DF_CSLog_Date DEFAULT (GETDATE()),
        CONSTRAINT PK_IGC_ChatServer_MessageLog PRIMARY KEY (Id)
    );
END
GO
