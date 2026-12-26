/* ============================================================================
   MU Online Season 22 Part 1-1 (IGC Server Suite)
   02_CharacterDB_Tables_Core.sql - Tabelas principais e view vCharacterPreview
   Aplicar em: [MuOnline] e [BattleCore]
   Reconstruido a partir de: zSources/DataServer/ (DSprotocol, GuildDB, FriendDB, etc.)
   Target: SQL Server 2012+
   ============================================================================ */

SET NOCOUNT ON;
GO

IF OBJECT_ID(N'dbo.IGC_Config', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_Config
    (
        param_name  VARCHAR(64)  NOT NULL,
        param_value VARCHAR(255) NOT NULL CONSTRAINT DF_IGC_Config_Value DEFAULT (''),
        CONSTRAINT PK_IGC_Config PRIMARY KEY (param_name)
    );
END
GO

IF OBJECT_ID(N'dbo.GameServerInfo', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.GameServerInfo
    (
        Number           INT    NOT NULL,
        ItemCount        BIGINT NOT NULL CONSTRAINT DF_GSI_ItemCount DEFAULT (1),
        ZenCount         BIGINT NOT NULL CONSTRAINT DF_GSI_ZenCount DEFAULT (0),
        AceItemCount     BIGINT NOT NULL CONSTRAINT DF_GSI_AceItemCount DEFAULT (0),
        GensRankingMonth INT    NOT NULL CONSTRAINT DF_GSI_GensMonth DEFAULT (1),
        GremorySerial    BIGINT NOT NULL CONSTRAINT DF_GSI_GremorySerial DEFAULT (1),
        CONSTRAINT PK_GameServerInfo PRIMARY KEY (Number)
    );
END
GO

IF OBJECT_ID(N'dbo.AccountCharacter', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.AccountCharacter
    (
        Number                   INT         IDENTITY(1,1) NOT NULL,
        Id                       VARCHAR(10) NOT NULL,
        GameID1                  VARCHAR(10) NULL,
        GameID2                  VARCHAR(10) NULL,
        GameID3                  VARCHAR(10) NULL,
        GameID4                  VARCHAR(10) NULL,
        GameID5                  VARCHAR(10) NULL,
        GameID6                  VARCHAR(10) NULL,
        GameID7                  VARCHAR(10) NULL,
        GameID8                  VARCHAR(10) NULL,
        GameID9                  VARCHAR(10) NULL,
        GameID10                 VARCHAR(10) NULL,
        GameIDC                  VARCHAR(10) NULL,
        MoveCnt                  TINYINT     NOT NULL CONSTRAINT DF_AC_MoveCnt DEFAULT (0),
        WarehouseExpansion       INT         NOT NULL CONSTRAINT DF_AC_WhExp DEFAULT (0),
        SecCode                  INT         NOT NULL CONSTRAINT DF_AC_SecCode DEFAULT (0),
        ILC                      INT         NOT NULL CONSTRAINT DF_AC_ILC DEFAULT (0),
        LastCreateDate           BIGINT      NOT NULL CONSTRAINT DF_AC_LastCreate DEFAULT (0),
        CharacterCreateCountUsed INT         NOT NULL CONSTRAINT DF_AC_CreateUsed DEFAULT (0),
        MagicGladiator           TINYINT     NOT NULL CONSTRAINT DF_AC_MG DEFAULT (0),
        DarkLord                 TINYINT     NOT NULL CONSTRAINT DF_AC_DL DEFAULT (0),
        Summoner                 TINYINT     NOT NULL CONSTRAINT DF_AC_SU DEFAULT (0),
        RageFighter              TINYINT     NOT NULL CONSTRAINT DF_AC_RF DEFAULT (0),
        GrowLancer               TINYINT     NOT NULL CONSTRAINT DF_AC_GL DEFAULT (0),
        RuneWizard               TINYINT     NOT NULL CONSTRAINT DF_AC_RW DEFAULT (0),
        Slayer                   TINYINT     NOT NULL CONSTRAINT DF_AC_SL DEFAULT (0),
        GunCrusher               TINYINT     NOT NULL CONSTRAINT DF_AC_GC DEFAULT (0),
        LightWizard              TINYINT     NOT NULL CONSTRAINT DF_AC_LW DEFAULT (0),
        LemuriaMage              TINYINT     NOT NULL CONSTRAINT DF_AC_LM DEFAULT (0),
        IllusionKnight           TINYINT     NOT NULL CONSTRAINT DF_AC_IK DEFAULT (0),
        Alchemist                TINYINT     NOT NULL CONSTRAINT DF_AC_AC DEFAULT (0),
        Crusader                 TINYINT     NOT NULL CONSTRAINT DF_AC_CR DEFAULT (0),
        CONSTRAINT PK_AccountCharacter PRIMARY KEY (Id)
    );
END
GO

IF OBJECT_ID(N'dbo.Character', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.Character
    (
        id                    INT            IDENTITY(1,1) NOT NULL,
        AccountID             VARCHAR(10)    NOT NULL,
        Name                  VARCHAR(10)    NOT NULL,
        cLevel                INT            NOT NULL CONSTRAINT DF_Char_cLevel DEFAULT (1),
        mLevel                INT            NOT NULL CONSTRAINT DF_Char_mLevel DEFAULT (0),
        [Class]               TINYINT        NOT NULL CONSTRAINT DF_Char_Class DEFAULT (0),
        LevelUpPoint          INT            NOT NULL CONSTRAINT DF_Char_LUP DEFAULT (0),
        mlPoint               INT            NOT NULL CONSTRAINT DF_Char_mlPoint DEFAULT (0),
        i4thSkillPoint        INT            NOT NULL CONSTRAINT DF_Char_4thSP DEFAULT (0),
        Experience            BIGINT         NOT NULL CONSTRAINT DF_Char_Exp DEFAULT (0),
        mlExperience          BIGINT         NOT NULL CONSTRAINT DF_Char_mlExp DEFAULT (0),
        mlNextExp             BIGINT         NOT NULL CONSTRAINT DF_Char_mlNextExp DEFAULT (0),
        Strength              INT            NOT NULL CONSTRAINT DF_Char_Str DEFAULT (18),
        Dexterity             INT            NOT NULL CONSTRAINT DF_Char_Dex DEFAULT (18),
        Vitality              INT            NOT NULL CONSTRAINT DF_Char_Vit DEFAULT (15),
        Energy                INT            NOT NULL CONSTRAINT DF_Char_Ene DEFAULT (30),
        Leadership            INT            NOT NULL CONSTRAINT DF_Char_Lead DEFAULT (0),
        AddStrength           INT            NOT NULL CONSTRAINT DF_Char_AddStr DEFAULT (0),
        AddDexterity          INT            NOT NULL CONSTRAINT DF_Char_AddDex DEFAULT (0),
        AddVitality           INT            NOT NULL CONSTRAINT DF_Char_AddVit DEFAULT (0),
        AddEnergy             INT            NOT NULL CONSTRAINT DF_Char_AddEne DEFAULT (0),
        AddLeadership         INT            NOT NULL CONSTRAINT DF_Char_AddLead DEFAULT (0),
        FruitAddPoint         INT            NOT NULL CONSTRAINT DF_Char_FruitAdd DEFAULT (0),
        FruitDecPoint         INT            NOT NULL CONSTRAINT DF_Char_FruitDec DEFAULT (0),
        Inventory             VARBINARY(MAX) NULL,
        MagicList             VARBINARY(MAX) NULL,
        Quest                 VARBINARY(MAX) NULL,
        MuHelperData          VARBINARY(MAX) NULL,
        MuHelperPlusData      VARBINARY(MAX) NULL,
        Money                 INT            NOT NULL CONSTRAINT DF_Char_Money DEFAULT (0),
        Ruud                  INT            NOT NULL CONSTRAINT DF_Char_Ruud DEFAULT (0),
        Life                  FLOAT          NOT NULL CONSTRAINT DF_Char_Life DEFAULT (60),
        MaxLife               FLOAT          NOT NULL CONSTRAINT DF_Char_MaxLife DEFAULT (60),
        Mana                  FLOAT          NOT NULL CONSTRAINT DF_Char_Mana DEFAULT (60),
        MaxMana               FLOAT          NOT NULL CONSTRAINT DF_Char_MaxMana DEFAULT (60),
        MapNumber             SMALLINT       NOT NULL CONSTRAINT DF_Char_Map DEFAULT (0),
        MapPosX               SMALLINT       NOT NULL CONSTRAINT DF_Char_MapX DEFAULT (125),
        MapPosY               SMALLINT       NOT NULL CONSTRAINT DF_Char_MapY DEFAULT (125),
        MapDir                TINYINT        NOT NULL CONSTRAINT DF_Char_MapDir DEFAULT (0),
        PkCount               INT            NOT NULL CONSTRAINT DF_Char_PkCount DEFAULT (0),
        PkLevel               INT            NOT NULL CONSTRAINT DF_Char_PkLevel DEFAULT (3),
        PkTime                INT            NOT NULL CONSTRAINT DF_Char_PkTime DEFAULT (0),
        MDate                 SMALLDATETIME  NOT NULL CONSTRAINT DF_Char_MDate DEFAULT (GETDATE()),
        LDate                 SMALLDATETIME  NOT NULL CONSTRAINT DF_Char_LDate DEFAULT (GETDATE()),
        CtlCode               TINYINT        NOT NULL CONSTRAINT DF_Char_CtlCode DEFAULT (0),
        ChatLimitTime         INT            NOT NULL CONSTRAINT DF_Char_ChatLimit DEFAULT (0),
        BlockChatTime         BIGINT         NOT NULL CONSTRAINT DF_Char_BlockChat DEFAULT (0),
        PenaltyMask           INT            NOT NULL CONSTRAINT DF_Char_Penalty DEFAULT (0),
        RESETS                INT            NOT NULL CONSTRAINT DF_Char_Resets DEFAULT (0),
        GrandResets           INT            NOT NULL CONSTRAINT DF_Char_GResets DEFAULT (0),
        Married               INT            NOT NULL CONSTRAINT DF_Char_Married DEFAULT (0),
        MarryName             VARCHAR(10)    NULL,
        InventoryExpansion    INT            NOT NULL CONSTRAINT DF_Char_InvExp DEFAULT (0),
        WinDuels              INT            NOT NULL CONSTRAINT DF_Char_WinDuels DEFAULT (0),
        LoseDuels             INT            NOT NULL CONSTRAINT DF_Char_LoseDuels DEFAULT (0),
        OpenHuntingLog        INT            NOT NULL CONSTRAINT DF_Char_HuntLog DEFAULT (0),
        StatCoin              INT            NOT NULL CONSTRAINT DF_Char_StatCoin DEFAULT (0),
        StatGP                INT            NOT NULL CONSTRAINT DF_Char_StatGP DEFAULT (0),
        MonStat               INT            NOT NULL CONSTRAINT DF_Char_MonStat DEFAULT (0),
        PCR                   INT            NOT NULL CONSTRAINT DF_Char_PCR DEFAULT (0),
        LVLB                  INT            NOT NULL CONSTRAINT DF_Char_LVLB DEFAULT (0),
        Age                   INT            NOT NULL CONSTRAINT DF_Char_Age DEFAULT (0),
        CJL                   INT            NOT NULL CONSTRAINT DF_Char_CJL DEFAULT (0),
        SIC                   INT            NOT NULL CONSTRAINT DF_Char_SIC DEFAULT (0),
        WingCoreType          INT            NOT NULL CONSTRAINT DF_Char_WingCoreType DEFAULT (0),
        WingCoreLevel         INT            NOT NULL CONSTRAINT DF_Char_WingCoreLevel DEFAULT (0),
        GiantMountType        INT            NOT NULL CONSTRAINT DF_Char_GiantMountType DEFAULT (0),
        GiantMountWear        INT            NOT NULL CONSTRAINT DF_Char_GiantMountWear DEFAULT (0),
        LastFreePotionUseTime BIGINT         NOT NULL CONSTRAINT DF_Char_FreePot DEFAULT (0),
        AutoStatStr           INT            NOT NULL CONSTRAINT DF_Char_AutoStr DEFAULT (0),
        AutoStatDex           INT            NOT NULL CONSTRAINT DF_Char_AutoDex DEFAULT (0),
        AutoStatVit           INT            NOT NULL CONSTRAINT DF_Char_AutoVit DEFAULT (0),
        AutoStatEne           INT            NOT NULL CONSTRAINT DF_Char_AutoEne DEFAULT (0),
        AutoStatCmd           INT            NOT NULL CONSTRAINT DF_Char_AutoCmd DEFAULT (0),
        AutoStatEnable        INT            NOT NULL CONSTRAINT DF_Char_AutoEn DEFAULT (0),
        AutoStatReset         INT            NOT NULL CONSTRAINT DF_Char_AutoRst DEFAULT (0),
        CONSTRAINT PK_Character PRIMARY KEY (Name)
    );

    CREATE UNIQUE INDEX IX_Character_id ON dbo.Character (id);
    CREATE INDEX IX_Character_AccountID ON dbo.Character (AccountID);
END
GO

IF OBJECT_ID(N'dbo.vCharacterPreview', N'V') IS NOT NULL
    DROP VIEW dbo.vCharacterPreview;
GO
CREATE VIEW dbo.vCharacterPreview
AS
    SELECT
        Name,
        AccountID,
        cLevel,
        mLevel,
        [Class],
        CtlCode,
        PkLevel,
        RESETS,
        SIC,
        WingCoreType,
        WingCoreLevel,
        Inventory
    FROM dbo.Character;
GO

IF OBJECT_ID(N'dbo.DefaultClassType', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.DefaultClassType
    (
        [Class]        TINYINT        NOT NULL,
        Strength       SMALLINT       NOT NULL CONSTRAINT DF_DCT_Str DEFAULT (18),
        Dexterity      SMALLINT       NOT NULL CONSTRAINT DF_DCT_Dex DEFAULT (18),
        Vitality       SMALLINT       NOT NULL CONSTRAINT DF_DCT_Vit DEFAULT (15),
        Energy         SMALLINT       NOT NULL CONSTRAINT DF_DCT_Ene DEFAULT (30),
        Leadership     SMALLINT       NOT NULL CONSTRAINT DF_DCT_Lead DEFAULT (0),
        Life           FLOAT          NOT NULL CONSTRAINT DF_DCT_Life DEFAULT (60),
        MaxLife        FLOAT          NOT NULL CONSTRAINT DF_DCT_MaxLife DEFAULT (60),
        Mana           FLOAT          NOT NULL CONSTRAINT DF_DCT_Mana DEFAULT (60),
        MaxMana        FLOAT          NOT NULL CONSTRAINT DF_DCT_MaxMana DEFAULT (60),
        LevelLife      FLOAT          NOT NULL CONSTRAINT DF_DCT_LLife DEFAULT (1.0),
        LevelMana      FLOAT          NOT NULL CONSTRAINT DF_DCT_LMana DEFAULT (2.0),
        VitalityToLife FLOAT          NOT NULL CONSTRAINT DF_DCT_VTL DEFAULT (2.0),
        EnergyToMana   FLOAT          NOT NULL CONSTRAINT DF_DCT_ETM DEFAULT (2.0),
        MapNumber      SMALLINT       NOT NULL CONSTRAINT DF_DCT_Map DEFAULT (0),
        MapPosX        SMALLINT       NOT NULL CONSTRAINT DF_DCT_MapX DEFAULT (125),
        MapPosY        SMALLINT       NOT NULL CONSTRAINT DF_DCT_MapY DEFAULT (125),
        GateNumber     SMALLINT       NOT NULL CONSTRAINT DF_DCT_Gate DEFAULT (17),
        Inventory      VARBINARY(MAX) NULL,
        MagicList      VARBINARY(MAX) NULL,
        Quest          VARBINARY(MAX) NULL,
        CONSTRAINT PK_DefaultClassType PRIMARY KEY ([Class])
    );
END
GO

IF OBJECT_ID(N'dbo.DefaultClassType_ManualPlay', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.DefaultClassType_ManualPlay
    (
        [Class]        TINYINT        NOT NULL,
        Strength       SMALLINT       NOT NULL CONSTRAINT DF_DCTM_Str DEFAULT (18),
        Dexterity      SMALLINT       NOT NULL CONSTRAINT DF_DCTM_Dex DEFAULT (18),
        Vitality       SMALLINT       NOT NULL CONSTRAINT DF_DCTM_Vit DEFAULT (15),
        Energy         SMALLINT       NOT NULL CONSTRAINT DF_DCTM_Ene DEFAULT (30),
        Leadership     SMALLINT       NOT NULL CONSTRAINT DF_DCTM_Lead DEFAULT (0),
        Life           FLOAT          NOT NULL CONSTRAINT DF_DCTM_Life DEFAULT (60),
        MaxLife        FLOAT          NOT NULL CONSTRAINT DF_DCTM_MaxLife DEFAULT (60),
        Mana           FLOAT          NOT NULL CONSTRAINT DF_DCTM_Mana DEFAULT (60),
        MaxMana        FLOAT          NOT NULL CONSTRAINT DF_DCTM_MaxMana DEFAULT (60),
        LevelLife      FLOAT          NOT NULL CONSTRAINT DF_DCTM_LLife DEFAULT (1.0),
        LevelMana      FLOAT          NOT NULL CONSTRAINT DF_DCTM_LMana DEFAULT (2.0),
        VitalityToLife FLOAT          NOT NULL CONSTRAINT DF_DCTM_VTL DEFAULT (2.0),
        EnergyToMana   FLOAT          NOT NULL CONSTRAINT DF_DCTM_ETM DEFAULT (2.0),
        MapNumber      SMALLINT       NOT NULL CONSTRAINT DF_DCTM_Map DEFAULT (0),
        MapPosX        SMALLINT       NOT NULL CONSTRAINT DF_DCTM_MapX DEFAULT (125),
        MapPosY        SMALLINT       NOT NULL CONSTRAINT DF_DCTM_MapY DEFAULT (125),
        GateNumber     SMALLINT       NOT NULL CONSTRAINT DF_DCTM_Gate DEFAULT (17),
        Inventory      VARBINARY(MAX) NULL,
        MagicList      VARBINARY(MAX) NULL,
        Quest          VARBINARY(MAX) NULL,
        CONSTRAINT PK_DefaultClassType_ManualPlay PRIMARY KEY ([Class])
    );
END
GO

IF OBJECT_ID(N'dbo.DefaultClassType_SpeedServer', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.DefaultClassType_SpeedServer
    (
        [Class]        TINYINT        NOT NULL,
        Strength       SMALLINT       NOT NULL CONSTRAINT DF_DCTS_Str DEFAULT (18),
        Dexterity      SMALLINT       NOT NULL CONSTRAINT DF_DCTS_Dex DEFAULT (18),
        Vitality       SMALLINT       NOT NULL CONSTRAINT DF_DCTS_Vit DEFAULT (15),
        Energy         SMALLINT       NOT NULL CONSTRAINT DF_DCTS_Ene DEFAULT (30),
        Leadership     SMALLINT       NOT NULL CONSTRAINT DF_DCTS_Lead DEFAULT (0),
        Life           FLOAT          NOT NULL CONSTRAINT DF_DCTS_Life DEFAULT (60),
        MaxLife        FLOAT          NOT NULL CONSTRAINT DF_DCTS_MaxLife DEFAULT (60),
        Mana           FLOAT          NOT NULL CONSTRAINT DF_DCTS_Mana DEFAULT (60),
        MaxMana        FLOAT          NOT NULL CONSTRAINT DF_DCTS_MaxMana DEFAULT (60),
        LevelLife      FLOAT          NOT NULL CONSTRAINT DF_DCTS_LLife DEFAULT (1.0),
        LevelMana      FLOAT          NOT NULL CONSTRAINT DF_DCTS_LMana DEFAULT (2.0),
        VitalityToLife FLOAT          NOT NULL CONSTRAINT DF_DCTS_VTL DEFAULT (2.0),
        EnergyToMana   FLOAT          NOT NULL CONSTRAINT DF_DCTS_ETM DEFAULT (2.0),
        MapNumber      SMALLINT       NOT NULL CONSTRAINT DF_DCTS_Map DEFAULT (0),
        MapPosX        SMALLINT       NOT NULL CONSTRAINT DF_DCTS_MapX DEFAULT (125),
        MapPosY        SMALLINT       NOT NULL CONSTRAINT DF_DCTS_MapY DEFAULT (125),
        GateNumber     SMALLINT       NOT NULL CONSTRAINT DF_DCTS_Gate DEFAULT (17),
        Inventory      VARBINARY(MAX) NULL,
        MagicList      VARBINARY(MAX) NULL,
        Quest          VARBINARY(MAX) NULL,
        CONSTRAINT PK_DefaultClassType_SpeedServer PRIMARY KEY ([Class])
    );
END
GO

IF OBJECT_ID(N'dbo.warehouse', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.warehouse
    (
        AccountID  VARCHAR(10)    NOT NULL,
        Items      VARBINARY(MAX) NULL,
        Money      INT            NOT NULL CONSTRAINT DF_WH_Money DEFAULT (0),
        EndUseDate SMALLDATETIME  NOT NULL CONSTRAINT DF_WH_EndUse DEFAULT (GETDATE()),
        DbVersion  TINYINT        NOT NULL CONSTRAINT DF_WH_DbVer DEFAULT (3),
        pw         SMALLINT       NOT NULL CONSTRAINT DF_WH_pw DEFAULT (0),
        WHOpen     TINYINT        NOT NULL CONSTRAINT DF_WH_Open DEFAULT (0),
        CONSTRAINT PK_warehouse PRIMARY KEY (AccountID)
    );
END
GO

IF OBJECT_ID(N'dbo.OptionData', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.OptionData
    (
        Name              VARCHAR(10)   NOT NULL,
        SkillKey          VARBINARY(64) NULL,
        GameOption        TINYINT       NOT NULL CONSTRAINT DF_OD_GameOpt DEFAULT (0),
        Qkey              TINYINT       NOT NULL CONSTRAINT DF_OD_Qkey DEFAULT (0),
        Wkey              TINYINT       NOT NULL CONSTRAINT DF_OD_Wkey DEFAULT (0),
        Ekey              TINYINT       NOT NULL CONSTRAINT DF_OD_Ekey DEFAULT (0),
        ChatWindow        TINYINT       NOT NULL CONSTRAINT DF_OD_ChatWin DEFAULT (0),
        Rkey              TINYINT       NOT NULL CONSTRAINT DF_OD_Rkey DEFAULT (0),
        QWERLevel         INT           NOT NULL CONSTRAINT DF_OD_QWERLvl DEFAULT (0),
        EnableChangeMode  TINYINT       NOT NULL CONSTRAINT DF_OD_ChgMode DEFAULT (0),
        SwitchModeTime    INT           NOT NULL CONSTRAINT DF_OD_SwTime DEFAULT (0),
        ScreenRefreshTime INT           NOT NULL CONSTRAINT DF_OD_ScrRef DEFAULT (0),
        PlayGuideLv       INT           NOT NULL CONSTRAINT DF_OD_PGLv DEFAULT (0),
        PlayGuideCK       INT           NOT NULL CONSTRAINT DF_OD_PGCK DEFAULT (0),
        MenuOrder         VARBINARY(64) NULL,
        CONSTRAINT PK_OptionData PRIMARY KEY (Name)
    );
END
GO

IF OBJECT_ID(N'dbo.MuItems', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.MuItems
    (
        serial       BIGINT        NOT NULL,
        realm        INT           NOT NULL CONSTRAINT DF_MuItems_Realm DEFAULT (0),
        storage      INT           NOT NULL CONSTRAINT DF_MuItems_Storage DEFAULT (0),
        pos          INT           NOT NULL CONSTRAINT DF_MuItems_Pos DEFAULT (0),
        character_id INT           NOT NULL CONSTRAINT DF_MuItems_CharId DEFAULT (0),
        account_id   INT           NOT NULL CONSTRAINT DF_MuItems_AccId DEFAULT (0),
        itemcode     INT           NOT NULL CONSTRAINT DF_MuItems_ItemCode DEFAULT (0),
        [level]      INT           NOT NULL CONSTRAINT DF_MuItems_Level DEFAULT (0),
        dur          INT           NOT NULL CONSTRAINT DF_MuItems_Dur DEFAULT (0),
        skill        INT           NOT NULL CONSTRAINT DF_MuItems_Skill DEFAULT (0),
        luck         INT           NOT NULL CONSTRAINT DF_MuItems_Luck DEFAULT (0),
        lifeopt      INT           NOT NULL CONSTRAINT DF_MuItems_LifeOpt DEFAULT (0),
        setopt       INT           NOT NULL CONSTRAINT DF_MuItems_SetOpt DEFAULT (0),
        excopt       INT           NOT NULL CONSTRAINT DF_MuItems_ExcOpt DEFAULT (0),
        socketbonus  INT           NOT NULL CONSTRAINT DF_MuItems_SockBonus DEFAULT (0),
        socketopt    VARBINARY(32) NULL,
        harmonyopt   INT           NOT NULL CONSTRAINT DF_MuItems_HarmOpt DEFAULT (0),
        opt380       INT           NOT NULL CONSTRAINT DF_MuItems_Opt380 DEFAULT (0),
        periodopt    INT           NOT NULL CONSTRAINT DF_MuItems_PeriodOpt DEFAULT (0),
        creationdate DATETIME      NOT NULL CONSTRAINT DF_MuItems_CreationDate DEFAULT (GETDATE()),
        created_at   DATETIME      NOT NULL CONSTRAINT DF_MuItems_Created DEFAULT (GETDATE()),
        CONSTRAINT PK_MuItems PRIMARY KEY (serial)
    );
END
ELSE
BEGIN
    IF COL_LENGTH(N'dbo.MuItems', N'realm') IS NULL
        ALTER TABLE dbo.MuItems ADD realm INT NOT NULL CONSTRAINT DF_MuItems_Realm DEFAULT (0);
    IF COL_LENGTH(N'dbo.MuItems', N'storage') IS NULL
        ALTER TABLE dbo.MuItems ADD storage INT NOT NULL CONSTRAINT DF_MuItems_Storage DEFAULT (0);
    IF COL_LENGTH(N'dbo.MuItems', N'pos') IS NULL
        ALTER TABLE dbo.MuItems ADD pos INT NOT NULL CONSTRAINT DF_MuItems_Pos DEFAULT (0);
    IF COL_LENGTH(N'dbo.MuItems', N'character_id') IS NULL
        ALTER TABLE dbo.MuItems ADD character_id INT NOT NULL CONSTRAINT DF_MuItems_CharId DEFAULT (0);
    IF COL_LENGTH(N'dbo.MuItems', N'account_id') IS NULL
        ALTER TABLE dbo.MuItems ADD account_id INT NOT NULL CONSTRAINT DF_MuItems_AccId DEFAULT (0);
    IF COL_LENGTH(N'dbo.MuItems', N'itemcode') IS NULL
        ALTER TABLE dbo.MuItems ADD itemcode INT NOT NULL CONSTRAINT DF_MuItems_ItemCode DEFAULT (0);
    IF COL_LENGTH(N'dbo.MuItems', N'level') IS NULL
        ALTER TABLE dbo.MuItems ADD [level] INT NOT NULL CONSTRAINT DF_MuItems_Level DEFAULT (0);
    IF COL_LENGTH(N'dbo.MuItems', N'dur') IS NULL
        ALTER TABLE dbo.MuItems ADD dur INT NOT NULL CONSTRAINT DF_MuItems_Dur DEFAULT (0);
    IF COL_LENGTH(N'dbo.MuItems', N'skill') IS NULL
        ALTER TABLE dbo.MuItems ADD skill INT NOT NULL CONSTRAINT DF_MuItems_Skill DEFAULT (0);
    IF COL_LENGTH(N'dbo.MuItems', N'luck') IS NULL
        ALTER TABLE dbo.MuItems ADD luck INT NOT NULL CONSTRAINT DF_MuItems_Luck DEFAULT (0);
    IF COL_LENGTH(N'dbo.MuItems', N'lifeopt') IS NULL
        ALTER TABLE dbo.MuItems ADD lifeopt INT NOT NULL CONSTRAINT DF_MuItems_LifeOpt DEFAULT (0);
    IF COL_LENGTH(N'dbo.MuItems', N'setopt') IS NULL
        ALTER TABLE dbo.MuItems ADD setopt INT NOT NULL CONSTRAINT DF_MuItems_SetOpt DEFAULT (0);
    IF COL_LENGTH(N'dbo.MuItems', N'excopt') IS NULL
        ALTER TABLE dbo.MuItems ADD excopt INT NOT NULL CONSTRAINT DF_MuItems_ExcOpt DEFAULT (0);
    IF COL_LENGTH(N'dbo.MuItems', N'socketbonus') IS NULL
        ALTER TABLE dbo.MuItems ADD socketbonus INT NOT NULL CONSTRAINT DF_MuItems_SockBonus DEFAULT (0);
    IF COL_LENGTH(N'dbo.MuItems', N'socketopt') IS NULL
        ALTER TABLE dbo.MuItems ADD socketopt VARBINARY(32) NULL;
    IF COL_LENGTH(N'dbo.MuItems', N'harmonyopt') IS NULL
        ALTER TABLE dbo.MuItems ADD harmonyopt INT NOT NULL CONSTRAINT DF_MuItems_HarmOpt DEFAULT (0);
    IF COL_LENGTH(N'dbo.MuItems', N'opt380') IS NULL
        ALTER TABLE dbo.MuItems ADD opt380 INT NOT NULL CONSTRAINT DF_MuItems_Opt380 DEFAULT (0);
    IF COL_LENGTH(N'dbo.MuItems', N'periodopt') IS NULL
        ALTER TABLE dbo.MuItems ADD periodopt INT NOT NULL CONSTRAINT DF_MuItems_PeriodOpt DEFAULT (0);
    IF COL_LENGTH(N'dbo.MuItems', N'creationdate') IS NULL
        ALTER TABLE dbo.MuItems ADD creationdate DATETIME NOT NULL CONSTRAINT DF_MuItems_CreationDate DEFAULT (GETDATE());
END
GO

IF OBJECT_ID(N'dbo.T_CurCharName', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.T_CurCharName
    (
        Name  VARCHAR(10) NOT NULL,
        cDate DATETIME    NOT NULL CONSTRAINT DF_CurCharName_Date DEFAULT (GETDATE()),
        CONSTRAINT PK_T_CurCharName PRIMARY KEY (Name)
    );
END
GO

IF OBJECT_ID(N'dbo.T_GMSystem', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.T_GMSystem
    (
        Name          VARCHAR(10) NOT NULL,
        AuthorityMask INT         NOT NULL CONSTRAINT DF_GM_Mask DEFAULT (0),
        Expiry        DATETIME    NOT NULL CONSTRAINT DF_GM_Expiry DEFAULT (DATEADD(YEAR, 10, GETDATE())),
        CONSTRAINT PK_T_GMSystem PRIMARY KEY (Name)
    );
END
GO

IF OBJECT_ID(N'dbo.T_PetItem_Info', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.T_PetItem_Info
    (
        ItemSerial BIGINT NOT NULL,
        Pet_Level  INT    NOT NULL CONSTRAINT DF_Pet_Lvl DEFAULT (1),
        Pet_Exp    BIGINT NOT NULL CONSTRAINT DF_Pet_Exp DEFAULT (0),
        CONSTRAINT PK_T_PetItem_Info PRIMARY KEY (ItemSerial)
    );
END
GO

IF OBJECT_ID(N'dbo.T_Event_Inventory', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.T_Event_Inventory
    (
        AccountID VARCHAR(10)    NOT NULL,
        Name      VARCHAR(10)    NOT NULL,
        Inventory VARBINARY(MAX) NULL,
        CONSTRAINT PK_T_Event_Inventory PRIMARY KEY (AccountID, Name)
    );
END
GO

/* T_InGameShop_Point tem exatamente 3 colunas (INSERT posicional em DSprotocol.cpp:4159) */
IF OBJECT_ID(N'dbo.T_InGameShop_Point', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.T_InGameShop_Point
    (
        AccountID   VARCHAR(10) NOT NULL,
        WCoin       INT         NOT NULL CONSTRAINT DF_IBS_WCoin DEFAULT (0),
        GoblinPoint INT         NOT NULL CONSTRAINT DF_IBS_GP DEFAULT (0),
        CONSTRAINT PK_T_InGameShop_Point PRIMARY KEY (AccountID)
    );
END
GO

IF OBJECT_ID(N'dbo.T_InGameShop_Items', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.T_InGameShop_Items
    (
        UniqueCode      INT          IDENTITY(1,1) NOT NULL,
        AuthCode        INT          NOT NULL CONSTRAINT DF_IBSI_Auth DEFAULT (0),
        AccountID       VARCHAR(10)  NOT NULL,
        Guid            INT          NOT NULL CONSTRAINT DF_IBSI_Guid DEFAULT (0),
        ProductID       INT          NOT NULL CONSTRAINT DF_IBSI_Prod DEFAULT (0),
        ItemCode        INT          NOT NULL CONSTRAINT DF_IBSI_Item DEFAULT (0),
        PackageID       INT          NOT NULL CONSTRAINT DF_IBSI_Pkg DEFAULT (0),
        ProductSeq      INT          NOT NULL CONSTRAINT DF_IBSI_Seq DEFAULT (0),
        PriceSeq        INT          NOT NULL CONSTRAINT DF_IBSI_Price DEFAULT (0),
        UniqueID1       INT          NOT NULL CONSTRAINT DF_IBSI_U1 DEFAULT (0),
        UniqueID2       INT          NOT NULL CONSTRAINT DF_IBSI_U2 DEFAULT (0),
        UniqueID3       INT          NOT NULL CONSTRAINT DF_IBSI_U3 DEFAULT (0),
        GiftFlag        TINYINT      NOT NULL CONSTRAINT DF_IBSI_Gift DEFAULT (0),
        GiftFrom        VARCHAR(10)  NULL,
        GiftMessage     VARCHAR(200) NULL,
        StorageType     CHAR(1)      NOT NULL CONSTRAINT DF_IBSI_StType DEFAULT ('S'),
        UsedItem        TINYINT      NOT NULL CONSTRAINT DF_IBSI_Used DEFAULT (0),
        BuyDate         DATETIME     NOT NULL CONSTRAINT DF_IBSI_BuyDate DEFAULT (GETDATE()),
        ExpireDate      DATETIME     NULL,
        ItemName        VARCHAR(128) NOT NULL CONSTRAINT DF_IBSI_Name DEFAULT (''),
        CONSTRAINT PK_T_InGameShop_Items PRIMARY KEY (UniqueCode)
    );

    CREATE INDEX IX_T_InGameShop_Items_Acc ON dbo.T_InGameShop_Items (AccountID, StorageType, UsedItem);
END
ELSE IF COL_LENGTH(N'dbo.T_InGameShop_Items', N'ItemName') IS NULL
    ALTER TABLE dbo.T_InGameShop_Items ADD ItemName VARCHAR(128) NOT NULL CONSTRAINT DF_IBSI_Name DEFAULT ('');
GO

IF OBJECT_ID(N'dbo.T_InGameShop_Log', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.T_InGameShop_Log
    (
        Id        BIGINT      IDENTITY(1,1) NOT NULL,
        AccountID VARCHAR(10) NOT NULL,
        ID1       INT         NOT NULL CONSTRAINT DF_IBSL_ID1 DEFAULT (0),
        ID2       INT         NOT NULL CONSTRAINT DF_IBSL_ID2 DEFAULT (0),
        ID3       INT         NOT NULL CONSTRAINT DF_IBSL_ID3 DEFAULT (0),
        CoinType  INT         NOT NULL CONSTRAINT DF_IBSL_Coin DEFAULT (0),
        Price     INT         NOT NULL CONSTRAINT DF_IBSL_Price DEFAULT (0),
        BuyDate   DATETIME    NOT NULL CONSTRAINT DF_IBSL_Date DEFAULT (GETDATE()),
        BuyType   VARCHAR(64) NOT NULL CONSTRAINT DF_IBSL_BuyType DEFAULT (''),
        CONSTRAINT PK_T_InGameShop_Log PRIMARY KEY (Id)
    );
END
ELSE IF COL_LENGTH(N'dbo.T_InGameShop_Log', N'BuyType') IS NULL
    ALTER TABLE dbo.T_InGameShop_Log ADD BuyType VARCHAR(64) NOT NULL CONSTRAINT DF_IBSL_BuyType DEFAULT ('');
GO

/* Guild & Union */
IF OBJECT_ID(N'dbo.Guild', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.Guild
    (
        Number   INT           IDENTITY(1,1) NOT NULL,
        G_Name   VARCHAR(8)    NOT NULL,
        G_Mark   VARBINARY(32) NULL,
        G_Score  INT           NOT NULL CONSTRAINT DF_Guild_Score DEFAULT (0),
        G_Master VARCHAR(10)   NOT NULL,
        G_Count  INT           NOT NULL CONSTRAINT DF_Guild_Count DEFAULT (0),
        G_Notice VARCHAR(60)   NULL,
        G_Type   INT           NOT NULL CONSTRAINT DF_Guild_Type DEFAULT (0),
        G_Rival  INT           NOT NULL CONSTRAINT DF_Guild_Rival DEFAULT (0),
        G_Union  INT           NOT NULL CONSTRAINT DF_Guild_Union DEFAULT (0),
        G_Buff   INT           NOT NULL CONSTRAINT DF_Guild_Buff DEFAULT (0),
        CONSTRAINT PK_Guild PRIMARY KEY (G_Name)
    );

    CREATE UNIQUE INDEX IX_Guild_Number ON dbo.Guild (Number);
END
GO

IF OBJECT_ID(N'dbo.GuildMember', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.GuildMember
    (
        Name     VARCHAR(10) NOT NULL,
        G_Name   VARCHAR(8)  NOT NULL,
        G_Level  TINYINT     NOT NULL CONSTRAINT DF_GM_Level DEFAULT (1),
        G_Status TINYINT     NOT NULL CONSTRAINT DF_GM_Status DEFAULT (0),
        CONSTRAINT PK_GuildMember PRIMARY KEY (Name)
    );

    CREATE INDEX IX_GuildMember_GName ON dbo.GuildMember (G_Name);
END
GO

IF OBJECT_ID(N'dbo.IGC_GuildLeaveDate', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_GuildLeaveDate
    (
        name                    VARCHAR(10) NOT NULL,
        last_leave_date         DATETIME    NOT NULL CONSTRAINT DF_GLD_Date DEFAULT (GETDATE()),
        last_leave_date_convert BIGINT      NOT NULL CONSTRAINT DF_GLD_Conv DEFAULT (0),
        CONSTRAINT PK_IGC_GuildLeaveDate PRIMARY KEY (name)
    );
END
GO

/* Friends & Mail */
IF OBJECT_ID(N'dbo.T_FriendMain', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.T_FriendMain
    (
        GUID      INT         IDENTITY(1,1) NOT NULL,
        Name      VARCHAR(10) NOT NULL,
        MemoCount INT         NOT NULL CONSTRAINT DF_FM_MemoCnt DEFAULT (0),
        MemoTotal INT         NOT NULL CONSTRAINT DF_FM_MemoTot DEFAULT (0),
        CONSTRAINT PK_T_FriendMain PRIMARY KEY (GUID)
    );

    CREATE UNIQUE INDEX IX_T_FriendMain_Name ON dbo.T_FriendMain (Name);
END
GO

IF OBJECT_ID(N'dbo.T_FriendList', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.T_FriendList
    (
        GUID       INT         NOT NULL,
        FriendGuid INT         NOT NULL,
        FriendName VARCHAR(10) NOT NULL,
        Del        TINYINT     NOT NULL CONSTRAINT DF_FL_Del DEFAULT (0),
        CONSTRAINT PK_T_FriendList PRIMARY KEY (GUID, FriendName)
    );
END
GO

IF OBJECT_ID(N'dbo.T_WaitFriend', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.T_WaitFriend
    (
        GUID       INT         NOT NULL,
        FriendGuid INT         NOT NULL,
        FriendName VARCHAR(10) NOT NULL,
        CONSTRAINT PK_T_WaitFriend PRIMARY KEY (GUID, FriendName)
    );
END
GO

IF OBJECT_ID(N'dbo.T_FriendMail', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.T_FriendMail
    (
        GUID       INT            NOT NULL,
        MemoIndex  INT            IDENTITY(11,1) NOT NULL,
        FriendName VARCHAR(10)    NOT NULL,
        wDate      SMALLDATETIME  NOT NULL CONSTRAINT DF_Mail_Date DEFAULT (GETDATE()),
        Subject    VARCHAR(50)    NOT NULL CONSTRAINT DF_Mail_Subj DEFAULT (''),
        bRead      TINYINT        NOT NULL CONSTRAINT DF_Mail_Read DEFAULT (0),
        Memo       VARBINARY(1000) NULL,
        Photo      VARBINARY(20)  NULL,
        Dir        TINYINT        NOT NULL CONSTRAINT DF_Mail_Dir DEFAULT (0),
        Act        TINYINT        NOT NULL CONSTRAINT DF_Mail_Act DEFAULT (0),
        CONSTRAINT PK_T_FriendMail PRIMARY KEY (GUID, MemoIndex)
    );
END
ELSE
BEGIN
    IF COL_LENGTH(N'dbo.T_FriendMail', N'Photo') IS NOT NULL AND COL_LENGTH(N'dbo.T_FriendMail', N'Photo') < 20
        ALTER TABLE dbo.T_FriendMail ALTER COLUMN Photo VARBINARY(20) NULL;
    IF ISNULL(IDENT_CURRENT(N'dbo.T_FriendMail'), 0) < 11
        DBCC CHECKIDENT (N'dbo.T_FriendMail', RESEED, 11);
END
GO

/* Castle Siege */
IF OBJECT_ID(N'dbo.MuCastle_DATA', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.MuCastle_DATA
    (
        MAP_SVR_GROUP       INT         NOT NULL,
        SIEGE_START_DATE    DATETIME    NOT NULL CONSTRAINT DF_MC_Start DEFAULT (DATEADD(DAY, DATEDIFF(DAY, 0, GETDATE()) - (DATEDIFF(DAY, 0, GETDATE()) + 1) % 7, 0)),
        SIEGE_END_DATE      DATETIME    NOT NULL CONSTRAINT DF_MC_End DEFAULT (DATEADD(DAY, DATEDIFF(DAY, 0, GETDATE()) - (DATEDIFF(DAY, 0, GETDATE()) + 1) % 7 + 7, 0)),
        SIEGE_GUILDLIST_SETTED BIT      NOT NULL CONSTRAINT DF_MC_Setted DEFAULT (0),
        SIEGE_ENDED         BIT         NOT NULL CONSTRAINT DF_MC_Ended DEFAULT (0),
        CASTLE_OCCUPY       BIT         NOT NULL CONSTRAINT DF_MC_Occupy DEFAULT (0),
        OWNER_GUILD         VARCHAR(8)  NOT NULL CONSTRAINT DF_MC_Owner DEFAULT (''),
        MONEY               MONEY       NOT NULL CONSTRAINT DF_MC_Money DEFAULT (0),
        TAX_RATE_CHAOS      INT         NOT NULL CONSTRAINT DF_MC_TaxChaos DEFAULT (0),
        TAX_RATE_STORE      INT         NOT NULL CONSTRAINT DF_MC_TaxStore DEFAULT (0),
        TAX_HUNT_ZONE       INT         NOT NULL CONSTRAINT DF_MC_TaxHunt DEFAULT (0),
        CONSTRAINT PK_MuCastle_DATA PRIMARY KEY (MAP_SVR_GROUP)
    );
END
GO

IF OBJECT_ID(N'dbo.MuCastle_NPC', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.MuCastle_NPC
    (
        MAP_SVR_GROUP INT NOT NULL,
        NPC_NUMBER    INT NOT NULL,
        NPC_INDEX     INT NOT NULL,
        NPC_DF_LEVEL  INT NOT NULL CONSTRAINT DF_MCNPC_DF DEFAULT (0),
        NPC_RG_LEVEL  INT NOT NULL CONSTRAINT DF_MCNPC_RG DEFAULT (0),
        NPC_MAXHP     INT NOT NULL CONSTRAINT DF_MCNPC_MaxHP DEFAULT (0),
        NPC_HP        INT NOT NULL CONSTRAINT DF_MCNPC_HP DEFAULT (0),
        NPC_X         INT NOT NULL CONSTRAINT DF_MCNPC_X DEFAULT (0),
        NPC_Y         INT NOT NULL CONSTRAINT DF_MCNPC_Y DEFAULT (0),
        NPC_DIR       INT NOT NULL CONSTRAINT DF_MCNPC_Dir DEFAULT (0),
        NPC_CREATEDATE DATETIME NOT NULL CONSTRAINT DF_MCNPC_Date DEFAULT (GETDATE()),
        CONSTRAINT PK_MuCastle_NPC PRIMARY KEY (MAP_SVR_GROUP, NPC_NUMBER, NPC_INDEX)
    );
END
GO

IF OBJECT_ID(N'dbo.MuCastle_REG_SIEGE', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.MuCastle_REG_SIEGE
    (
        MAP_SVR_GROUP INT        NOT NULL,
        REG_SIEGE_GUILD VARCHAR(8) NOT NULL,
        REG_MARKS     INT        NOT NULL CONSTRAINT DF_MCRS_Marks DEFAULT (0),
        IS_GIVEUP     BIT        NOT NULL CONSTRAINT DF_MCRS_GiveUp DEFAULT (0),
        SEQ_NUM       INT        IDENTITY(1,1) NOT NULL,
        CONSTRAINT PK_MuCastle_REG_SIEGE PRIMARY KEY (MAP_SVR_GROUP, REG_SIEGE_GUILD)
    );
END
GO

IF OBJECT_ID(N'dbo.MuCastle_SIEGE_GUILDLIST', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.MuCastle_SIEGE_GUILDLIST
    (
        MAP_SVR_GROUP INT        NOT NULL,
        GUILD_NAME    VARCHAR(8) NOT NULL,
        GUILD_ID      INT        NOT NULL CONSTRAINT DF_MCSG_ID DEFAULT (0),
        GUILD_INVOLVED BIT       NOT NULL CONSTRAINT DF_MCSG_Inv DEFAULT (0),
        GUILD_SCORE   INT        NOT NULL CONSTRAINT DF_MCSG_Score DEFAULT (0),
        CONSTRAINT PK_MuCastle_SIEGE_GUILDLIST PRIMARY KEY (MAP_SVR_GROUP, GUILD_NAME)
    );
END
GO

IF OBJECT_ID(N'dbo.C_PlayerKiller_Info', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.C_PlayerKiller_Info
    (
        Id         BIGINT      IDENTITY(1,1) NOT NULL,
        Victim     VARCHAR(10) NOT NULL,
        Killer     VARCHAR(10) NOT NULL,
        KillDate   DATETIME    NOT NULL CONSTRAINT DF_PK_Date DEFAULT (GETDATE()),
        ServerType INT         NOT NULL CONSTRAINT DF_PK_SrvType DEFAULT (0),
        ServerCode INT         NOT NULL CONSTRAINT DF_PK_SrvCode DEFAULT (0),
        MapNumber  INT         NOT NULL CONSTRAINT DF_PK_Map DEFAULT (0),
        CONSTRAINT PK_C_PlayerKiller_Info PRIMARY KEY (Id)
    );
END
GO

IF OBJECT_ID(N'dbo.T_MU2003_EVENT', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.T_MU2003_EVENT
    (
        AccountID   VARCHAR(10) NOT NULL,
        EventChips  INT         NOT NULL CONSTRAINT DF_MU2003_Chips DEFAULT (0),
        Check_Code  INT         NOT NULL CONSTRAINT DF_MU2003_Check DEFAULT (0),
        MuttoNumber INT         NOT NULL CONSTRAINT DF_MU2003_Mutto DEFAULT (0),
        CONSTRAINT PK_T_MU2003_EVENT PRIMARY KEY (AccountID)
    );
END
GO

IF OBJECT_ID(N'dbo.T_BombGameScore', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.T_BombGameScore
    (
        AccountID   VARCHAR(10) NOT NULL,
        Name        VARCHAR(10) NOT NULL,
        mTotalScore INT         NOT NULL CONSTRAINT DF_Bomb_Score DEFAULT (0),
        CONSTRAINT PK_T_BombGameScore PRIMARY KEY (AccountID, Name)
    );
END
GO

/* Crywolf */
IF OBJECT_ID(N'dbo.MuCrywolf_DATA', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.MuCrywolf_DATA
    (
        MAP_SVR_GROUP  INT NOT NULL,
        CRYWOLF_OCCUFY INT NOT NULL CONSTRAINT DF_CW_Occufy DEFAULT (0),
        CRYWOLF_STATE  INT NOT NULL CONSTRAINT DF_CW_State DEFAULT (0),
        CONSTRAINT PK_MuCrywolf_DATA PRIMARY KEY (MAP_SVR_GROUP)
    );
END
GO

/* ChatServer Log (referenciado em 7. ChatServer/config.ini) */
IF OBJECT_ID(N'dbo.IGC_ChatServer_MessageLog', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_ChatServer_MessageLog
    (
        Id         BIGINT        IDENTITY(1,1) NOT NULL,
        RoomID     INT           NOT NULL CONSTRAINT DF_CSLog_Room DEFAULT (0),
        Sender     VARCHAR(10)   NOT NULL CONSTRAINT DF_CSLog_Sender DEFAULT (''),
        Receiver   VARCHAR(10)   NOT NULL CONSTRAINT DF_CSLog_Recv DEFAULT (''),
        Message    NVARCHAR(1024) NOT NULL CONSTRAINT DF_CSLog_Msg DEFAULT (N''),
        SentAt     DATETIME      NOT NULL CONSTRAINT DF_CSLog_Date DEFAULT (GETDATE()),
        CONSTRAINT PK_IGC_ChatServer_MessageLog PRIMARY KEY (Id)
    );
END
GO
