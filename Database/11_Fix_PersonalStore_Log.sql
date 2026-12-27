/* =====================================================================
   11_Fix_PersonalStore_Log.sql
   Run in the character database (MuOnline). Can be run again.

   PersonalStoreDS.cpp InsertLog writes 16 values by position. The first version of the table had 7 columns: every insert failed,
   and a sale is only finished after its log line, so the seller lost the item and never got the zen, and an offer could not be
   taken back. An old table with rows is kept under another name.
   ===================================================================== */
IF OBJECT_ID(N'dbo.IGC_PersonalStore_Log', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_PersonalStore_Log', N'item_5') IS NULL
BEGIN
    IF EXISTS (SELECT 1 FROM dbo.IGC_PersonalStore_Log)
    BEGIN
        EXEC sp_rename N'dbo.PK_IGC_PersonalStore_Log', N'PK_IGC_PersonalStore_Log_v1';
        EXEC sp_rename N'dbo.IGC_PersonalStore_Log', N'IGC_PersonalStore_Log_v1';
    END
    ELSE
        DROP TABLE dbo.IGC_PersonalStore_Log;
END
GO

IF OBJECT_ID(N'dbo.IGC_PersonalStore_Log', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_PersonalStore_Log
    (
        id             BIGINT       IDENTITY(1,1) NOT NULL,
        log_type       INT          NOT NULL,
        buyer_account  VARCHAR(10)  NOT NULL,
        buyer          VARCHAR(10)  NOT NULL,
        seller_account VARCHAR(10)  NOT NULL,
        seller         VARCHAR(10)  NOT NULL,
        offer_id       INT          NOT NULL,
        offer_type     INT          NOT NULL,
        price_zen      INT          NOT NULL,
        price_bless    INT          NOT NULL,
        price_soul     INT          NOT NULL,
        item_1         VARCHAR(512) NOT NULL,
        item_2         VARCHAR(512) NOT NULL,
        item_3         VARCHAR(512) NOT NULL,
        item_4         VARCHAR(512) NOT NULL,
        item_5         VARCHAR(512) NOT NULL,
        log_date       DATETIME     NOT NULL,
        CONSTRAINT PK_IGC_PersonalStore_Log PRIMARY KEY (id)
    );
END
GO
