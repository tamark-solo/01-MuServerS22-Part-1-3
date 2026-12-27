/* ============================================================================
   MU Online Season 22 Part 1-1 (IGC Server Suite)
   03_CharacterDB_Tables_S22.sql - Tabelas estendidas / Season 22
   Aplicar em: [MuOnline] e [BattleCore]
   Reconstruido a partir de: zSources/DataServer/
   Target: SQL Server 2012+
   ============================================================================ */

SET NOCOUNT ON;
GO

/* ---- Muun & Pentagram & WingCore & Artifact & AbilityCard ---- */
IF OBJECT_ID(N'dbo.IGC_Muun_Inventory', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_Muun_Inventory
    (
        Name  VARCHAR(10)    NOT NULL,
        Items VARBINARY(MAX) NULL,
        CONSTRAINT PK_IGC_Muun_Inventory PRIMARY KEY (Name)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_Muun_Period', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_Muun_Period', N'ExpireDateConvert') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_Muun_Period) DROP TABLE dbo.IGC_Muun_Period;');
GO
IF OBJECT_ID(N'dbo.IGC_Muun_Period', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_Muun_Period
    (
        Name              VARCHAR(10) NOT NULL,
        ItemType          INT         NOT NULL,
        Serial            BIGINT      NOT NULL,
        Duration          INT         NOT NULL CONSTRAINT DF_MuunPer_Dur DEFAULT (0),
        ExpireDateConvert BIGINT      NOT NULL CONSTRAINT DF_MuunPer_Exp DEFAULT (0),
        UsedInfo          TINYINT     NOT NULL CONSTRAINT DF_MuunPer_Used DEFAULT (1),
        CONSTRAINT PK_IGC_Muun_Period PRIMARY KEY (Name, ItemType, Serial)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_Muun_ConditionInfo', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_Muun_ConditionInfo', N'ConditionType') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_Muun_ConditionInfo) DROP TABLE dbo.IGC_Muun_ConditionInfo;');
GO
IF OBJECT_ID(N'dbo.IGC_Muun_ConditionInfo', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_Muun_ConditionInfo
    (
        Name          VARCHAR(10) NOT NULL,
        SlotIndex     INT         NOT NULL,
        ConditionType INT         NOT NULL CONSTRAINT DF_MuunCond_Type DEFAULT (0),
        [Value]       INT         NOT NULL CONSTRAINT DF_MuunCond_Val DEFAULT (0),
        CONSTRAINT PK_IGC_Muun_ConditionInfo PRIMARY KEY (Name, SlotIndex)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_PentagramInfo', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_PentagramInfo', N'SetOption') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_PentagramInfo) DROP TABLE dbo.IGC_PentagramInfo;');
GO
IF OBJECT_ID(N'dbo.IGC_PentagramInfo', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_PentagramInfo
    (
        UserGuid      INT         NOT NULL CONSTRAINT DF_Penta_UG DEFAULT (0),
        AccountID     VARCHAR(10) NOT NULL,
        Name          VARCHAR(10) NOT NULL,
        JewelPos      INT         NOT NULL,
        JewelIndex    INT         NOT NULL,
        ItemType      INT         NOT NULL CONSTRAINT DF_Penta_IT DEFAULT (0),
        ItemIndex     INT         NOT NULL CONSTRAINT DF_Penta_II DEFAULT (0),
        MainAttribute INT         NOT NULL CONSTRAINT DF_Penta_MA DEFAULT (0),
        JewelLevel    INT         NOT NULL CONSTRAINT DF_Penta_Lvl DEFAULT (0),
        Rank1         INT         NOT NULL CONSTRAINT DF_Penta_R1N DEFAULT (0),
        Rank1Level    INT         NOT NULL CONSTRAINT DF_Penta_R1L DEFAULT (0),
        Rank2         INT         NOT NULL CONSTRAINT DF_Penta_R2N DEFAULT (0),
        Rank2Level    INT         NOT NULL CONSTRAINT DF_Penta_R2L DEFAULT (0),
        Rank3         INT         NOT NULL CONSTRAINT DF_Penta_R3N DEFAULT (0),
        Rank3Level    INT         NOT NULL CONSTRAINT DF_Penta_R3L DEFAULT (0),
        Rank4         INT         NOT NULL CONSTRAINT DF_Penta_R4N DEFAULT (0),
        Rank4Level    INT         NOT NULL CONSTRAINT DF_Penta_R4L DEFAULT (0),
        Rank5         INT         NOT NULL CONSTRAINT DF_Penta_R5N DEFAULT (0),
        Rank5Level    INT         NOT NULL CONSTRAINT DF_Penta_R5L DEFAULT (0),
        SetOption     INT         NOT NULL CONSTRAINT DF_Penta_SetOpt DEFAULT (0),
        CONSTRAINT PK_IGC_PentagramInfo PRIMARY KEY (AccountID, Name, JewelPos, JewelIndex)
    );
END
ELSE
BEGIN
    IF COL_LENGTH(N'dbo.IGC_PentagramInfo', N'JewelLevel') IS NULL
        ALTER TABLE dbo.IGC_PentagramInfo ADD JewelLevel INT NOT NULL CONSTRAINT DF_Penta_Lvl DEFAULT (0);
    IF COL_LENGTH(N'dbo.IGC_PentagramInfo', N'Rank1') IS NULL
        ALTER TABLE dbo.IGC_PentagramInfo ADD Rank1 INT NOT NULL CONSTRAINT DF_Penta_R1N DEFAULT (0);
    IF COL_LENGTH(N'dbo.IGC_PentagramInfo', N'Rank2') IS NULL
        ALTER TABLE dbo.IGC_PentagramInfo ADD Rank2 INT NOT NULL CONSTRAINT DF_Penta_R2N DEFAULT (0);
    IF COL_LENGTH(N'dbo.IGC_PentagramInfo', N'Rank3') IS NULL
        ALTER TABLE dbo.IGC_PentagramInfo ADD Rank3 INT NOT NULL CONSTRAINT DF_Penta_R3N DEFAULT (0);
    IF COL_LENGTH(N'dbo.IGC_PentagramInfo', N'Rank4') IS NULL
        ALTER TABLE dbo.IGC_PentagramInfo ADD Rank4 INT NOT NULL CONSTRAINT DF_Penta_R4N DEFAULT (0);
    IF COL_LENGTH(N'dbo.IGC_PentagramInfo', N'Rank5') IS NULL
        ALTER TABLE dbo.IGC_PentagramInfo ADD Rank5 INT NOT NULL CONSTRAINT DF_Penta_R5N DEFAULT (0);
    IF COL_LENGTH(N'dbo.IGC_PentagramInfo', N'SetOption') IS NULL
        ALTER TABLE dbo.IGC_PentagramInfo ADD SetOption INT NOT NULL CONSTRAINT DF_Penta_SetOpt DEFAULT (0);
END
GO

IF OBJECT_ID(N'dbo.IGC_WingCoreInfo', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_WingCoreInfo', N'Storage') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_WingCoreInfo) DROP TABLE dbo.IGC_WingCoreInfo;');
GO
IF OBJECT_ID(N'dbo.IGC_WingCoreInfo', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_WingCoreInfo
    (
        UserGuid   INT         NOT NULL CONSTRAINT DF_WC_UG DEFAULT (0),
        AccountID  VARCHAR(10) NOT NULL,
        Name       VARCHAR(10) NOT NULL,
        [Storage]  INT         NOT NULL,
        CoreIndex  INT         NOT NULL,
        ItemType   INT         NOT NULL CONSTRAINT DF_WC_ItemType DEFAULT (0),
        CoreLevel  INT         NOT NULL CONSTRAINT DF_WC_Lvl DEFAULT (0),
        Option1    INT         NOT NULL CONSTRAINT DF_WC_Op1 DEFAULT (0),
        Option2    INT         NOT NULL CONSTRAINT DF_WC_Op2 DEFAULT (0),
        CONSTRAINT PK_IGC_WingCoreInfo PRIMARY KEY (AccountID, Name, [Storage], CoreIndex)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_WingVoucherInfo', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_WingVoucherInfo
    (
        item_serial     BIGINT NOT NULL,
        selected_wing   INT    NOT NULL CONSTRAINT DF_WV_Wing DEFAULT (0),
        rand_optionlist INT    NOT NULL CONSTRAINT DF_WV_Opt DEFAULT (0),
        CONSTRAINT PK_IGC_WingVoucherInfo PRIMARY KEY (item_serial)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_ArtifactInfo', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_ArtifactInfo
    (
        Name          VARCHAR(10) NOT NULL,
        Serial        BIGINT      NOT NULL,
        Position      INT         NOT NULL CONSTRAINT DF_Art_Pos DEFAULT (0),
        ArtifactLevel INT         NOT NULL CONSTRAINT DF_Art_Lvl DEFAULT (0),
        ArtifactType  INT         NOT NULL CONSTRAINT DF_Art_Type DEFAULT (0),
        Option1Index  INT         NOT NULL CONSTRAINT DF_Art_O1I DEFAULT (0),
        Option1Value  INT         NOT NULL CONSTRAINT DF_Art_O1V DEFAULT (0),
        Option2Index  INT         NOT NULL CONSTRAINT DF_Art_O2I DEFAULT (0),
        Option2Value  INT         NOT NULL CONSTRAINT DF_Art_O2V DEFAULT (0),
        Option3Index  INT         NOT NULL CONSTRAINT DF_Art_O3I DEFAULT (0),
        Option3Value  INT         NOT NULL CONSTRAINT DF_Art_O3V DEFAULT (0),
        InventoryType INT         NOT NULL CONSTRAINT DF_Art_InvType DEFAULT (0),
        Page          INT         NOT NULL CONSTRAINT DF_Art_Page DEFAULT (0),
        CONSTRAINT PK_IGC_ArtifactInfo PRIMARY KEY (Name, Serial)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_AbilityCardInfo', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_AbilityCardInfo
    (
        id             INT         IDENTITY(1,1) NOT NULL,
        Name           VARCHAR(10) NOT NULL,
        Pos            INT         NOT NULL CONSTRAINT DF_ACard_Pos DEFAULT (0),
        ItemCode       INT         NOT NULL CONSTRAINT DF_ACard_Code DEFAULT (0),
        ItemLevel      INT         NOT NULL CONSTRAINT DF_ACard_Lvl DEFAULT (0),
        ItemCount      INT         NOT NULL CONSTRAINT DF_ACard_Cnt DEFAULT (0),
        OptionIndex    INT         NOT NULL CONSTRAINT DF_ACard_Opt DEFAULT (0),
        AddOptionIndex INT         NOT NULL CONSTRAINT DF_ACard_AddOpt DEFAULT (0),
        ItemSerial     BIGINT      NOT NULL CONSTRAINT DF_ACard_Ser DEFAULT (0),
        CONSTRAINT PK_IGC_AbilityCardInfo PRIMARY KEY (id)
    );

    CREATE INDEX IX_IGC_AbilityCardInfo_Name ON dbo.IGC_AbilityCardInfo (Name);
END
GO

IF OBJECT_ID(N'dbo.ExtendedItemOption', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.ExtendedItemOption
    (
        ItemSerial  BIGINT NOT NULL,
        OptionIndex INT    NOT NULL,
        OptionId    INT    NOT NULL CONSTRAINT DF_EIO_Id DEFAULT (0),
        [Level]     INT    NOT NULL CONSTRAINT DF_EIO_Lvl DEFAULT (0),
        CONSTRAINT PK_ExtendedItemOption PRIMARY KEY (ItemSerial, OptionIndex)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_HarmonyItemData', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_HarmonyItemData
    (
        Serial    BIGINT NOT NULL,
        Opt1      INT    NOT NULL CONSTRAINT DF_Harm_O1 DEFAULT (0),
        Opt1value INT    NOT NULL CONSTRAINT DF_Harm_O1V DEFAULT (0),
        Opt2      INT    NOT NULL CONSTRAINT DF_Harm_O2 DEFAULT (0),
        Opt2value INT    NOT NULL CONSTRAINT DF_Harm_O2V DEFAULT (0),
        Opt3      INT    NOT NULL CONSTRAINT DF_Harm_O3 DEFAULT (0),
        Opt3value INT    NOT NULL CONSTRAINT DF_Harm_O3V DEFAULT (0),
        CONSTRAINT PK_IGC_HarmonyItemData PRIMARY KEY (Serial)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_ExperienceRecoveryPotion', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_ExperienceRecoveryPotion
    (
        Id         BIGINT      IDENTITY(1,1) NOT NULL,
        Name       VARCHAR(10) NOT NULL,
        Experience BIGINT      NOT NULL CONSTRAINT DF_ERP_Exp DEFAULT (0),
        DeathTime  BIGINT      NOT NULL CONSTRAINT DF_ERP_DT DEFAULT (0),
        CONSTRAINT PK_IGC_ExperienceRecoveryPotion PRIMARY KEY (Id)
    );

    CREATE INDEX IX_IGC_ExpRecPot_Name ON dbo.IGC_ExperienceRecoveryPotion (Name, DeathTime DESC);
END
GO

/* ---- Personal Store (New S22 schema) ---- */
IF OBJECT_ID(N'dbo.IGC_PersonalStore_Items', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_PersonalStore_Items
    (
        id                INT     IDENTITY(1,1) NOT NULL,
        item_type         TINYINT NOT NULL CONSTRAINT DF_PSI_Type DEFAULT (0),
        item_index        INT     NOT NULL CONSTRAINT DF_PSI_Idx DEFAULT (0),
        item_level        TINYINT NOT NULL CONSTRAINT DF_PSI_Lvl DEFAULT (0),
        item_durability   TINYINT NOT NULL CONSTRAINT DF_PSI_Dur DEFAULT (0),
        item_skill        TINYINT NOT NULL CONSTRAINT DF_PSI_Skill DEFAULT (0),
        item_luck         TINYINT NOT NULL CONSTRAINT DF_PSI_Luck DEFAULT (0),
        item_option       TINYINT NOT NULL CONSTRAINT DF_PSI_Opt DEFAULT (0),
        item_exc_option   TINYINT NOT NULL CONSTRAINT DF_PSI_Exc DEFAULT (0),
        item_set_option   TINYINT NOT NULL CONSTRAINT DF_PSI_Set DEFAULT (0),
        item_option_ex    TINYINT NOT NULL CONSTRAINT DF_PSI_Ex DEFAULT (0),
        item_joh_option   TINYINT NOT NULL CONSTRAINT DF_PSI_JoH DEFAULT (0),
        item_socket_1     TINYINT NOT NULL CONSTRAINT DF_PSI_S1 DEFAULT (255),
        item_socket_2     TINYINT NOT NULL CONSTRAINT DF_PSI_S2 DEFAULT (255),
        item_socket_3     TINYINT NOT NULL CONSTRAINT DF_PSI_S3 DEFAULT (255),
        item_socket_4     TINYINT NOT NULL CONSTRAINT DF_PSI_S4 DEFAULT (255),
        item_socket_5     TINYINT NOT NULL CONSTRAINT DF_PSI_S5 DEFAULT (255),
        item_socket_bonus TINYINT NOT NULL CONSTRAINT DF_PSI_SB DEFAULT (255),
        item_optslot_1    INT     NOT NULL CONSTRAINT DF_PSI_OS1 DEFAULT (0),
        item_optslot_2    INT     NOT NULL CONSTRAINT DF_PSI_OS2 DEFAULT (0),
        item_optslot_3    INT     NOT NULL CONSTRAINT DF_PSI_OS3 DEFAULT (0),
        item_serial       BIGINT  NOT NULL CONSTRAINT DF_PSI_Ser DEFAULT (0),
        item_muun_expire  BIGINT  NOT NULL CONSTRAINT DF_PSI_MuunExp DEFAULT (0),
        CONSTRAINT PK_IGC_PersonalStore_Items PRIMARY KEY (id)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_PersonalStore_Offer', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_PersonalStore_Offer
    (
        id          INT     IDENTITY(1,1) NOT NULL,
        offer_type  TINYINT NOT NULL CONSTRAINT DF_PSO_Type DEFAULT (0),
        price_money INT     NOT NULL CONSTRAINT DF_PSO_Money DEFAULT (0),
        price_bless INT     NOT NULL CONSTRAINT DF_PSO_Bless DEFAULT (0),
        price_soul  INT     NOT NULL CONSTRAINT DF_PSO_Soul DEFAULT (0),
        item_id_1   INT     NOT NULL CONSTRAINT DF_PSO_I1 DEFAULT (-1),
        item_id_2   INT     NOT NULL CONSTRAINT DF_PSO_I2 DEFAULT (-1),
        item_id_3   INT     NOT NULL CONSTRAINT DF_PSO_I3 DEFAULT (-1),
        item_id_4   INT     NOT NULL CONSTRAINT DF_PSO_I4 DEFAULT (-1),
        item_id_5   INT     NOT NULL CONSTRAINT DF_PSO_I5 DEFAULT (-1),
        CONSTRAINT PK_IGC_PersonalStore_Offer PRIMARY KEY (id)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_PersonalStore_Info', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_PersonalStore_Info
    (
        id          INT          IDENTITY(1,1) NOT NULL,
        account     VARCHAR(10)  NOT NULL,
        name        VARCHAR(10)  NOT NULL,
        store_title VARCHAR(64)  NOT NULL CONSTRAINT DF_PSInfo_Title DEFAULT (''),
        offer_id_1  INT          NOT NULL CONSTRAINT DF_PSInfo_O1 DEFAULT (-1),
        offer_id_2  INT          NOT NULL CONSTRAINT DF_PSInfo_O2 DEFAULT (-1),
        offer_id_3  INT          NOT NULL CONSTRAINT DF_PSInfo_O3 DEFAULT (-1),
        offer_id_4  INT          NOT NULL CONSTRAINT DF_PSInfo_O4 DEFAULT (-1),
        offer_id_5  INT          NOT NULL CONSTRAINT DF_PSInfo_O5 DEFAULT (-1),
        offer_id_6  INT          NOT NULL CONSTRAINT DF_PSInfo_O6 DEFAULT (-1),
        offer_id_7  INT          NOT NULL CONSTRAINT DF_PSInfo_O7 DEFAULT (-1),
        offer_id_8  INT          NOT NULL CONSTRAINT DF_PSInfo_O8 DEFAULT (-1),
        offer_id_9  INT          NOT NULL CONSTRAINT DF_PSInfo_O9 DEFAULT (-1),
        offer_id_10 INT          NOT NULL CONSTRAINT DF_PSInfo_O10 DEFAULT (-1),
        offer_id_11 INT          NOT NULL CONSTRAINT DF_PSInfo_O11 DEFAULT (-1),
        offer_id_12 INT          NOT NULL CONSTRAINT DF_PSInfo_O12 DEFAULT (-1),
        offer_id_13 INT          NOT NULL CONSTRAINT DF_PSInfo_O13 DEFAULT (-1),
        offer_id_14 INT          NOT NULL CONSTRAINT DF_PSInfo_O14 DEFAULT (-1),
        offer_id_15 INT          NOT NULL CONSTRAINT DF_PSInfo_O15 DEFAULT (-1),
        offer_id_16 INT          NOT NULL CONSTRAINT DF_PSInfo_O16 DEFAULT (-1),
        offer_id_17 INT          NOT NULL CONSTRAINT DF_PSInfo_O17 DEFAULT (-1),
        offer_id_18 INT          NOT NULL CONSTRAINT DF_PSInfo_O18 DEFAULT (-1),
        offer_id_19 INT          NOT NULL CONSTRAINT DF_PSInfo_O19 DEFAULT (-1),
        offer_id_20 INT          NOT NULL CONSTRAINT DF_PSInfo_O20 DEFAULT (-1),
        CONSTRAINT PK_IGC_PersonalStore_Info PRIMARY KEY (id)
    );

    CREATE UNIQUE INDEX IX_IGC_PStore_Info_Name ON dbo.IGC_PersonalStore_Info (name);
END
GO

IF OBJECT_ID(N'dbo.IGC_PersonalStore_ChangeName', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_PersonalStore_ChangeName
    (
        id           INT         IDENTITY(1,1) NOT NULL,
        character_id INT         NOT NULL,
        old_name     VARCHAR(10) NOT NULL,
        new_name     VARCHAR(10) NOT NULL,
        changed_at   DATETIME    NOT NULL CONSTRAINT DF_PSCN_At DEFAULT (GETDATE()),
        CONSTRAINT PK_IGC_PersonalStore_ChangeName PRIMARY KEY (id)
    );
END
GO

/* DataServer PersonalStoreDS.cpp InsertLog writes the 16 columns after id by position, in this order */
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

/* ---- Season Pass ---- */
IF OBJECT_ID(N'dbo.IGC_SeasonPass', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_SeasonPass
    (
        character_id        INT    NOT NULL,
        pass_id             INT    NOT NULL CONSTRAINT DF_SP_Id DEFAULT (0),
        pass_type           INT    NOT NULL CONSTRAINT DF_SP_Type DEFAULT (0),
        pass_level          INT    NOT NULL CONSTRAINT DF_SP_Lvl DEFAULT (0),
        pass_experience     INT    NOT NULL CONSTRAINT DF_SP_Exp DEFAULT (0),
        today_exp           INT    NOT NULL CONSTRAINT DF_SP_Today DEFAULT (0),
        complete_mission    INT    NOT NULL CONSTRAINT DF_SP_Comp DEFAULT (0),
        mu_pass_reward      INT    NOT NULL CONSTRAINT DF_SP_MuRew DEFAULT (0),
        gold_pass_reward    INT    NOT NULL CONSTRAINT DF_SP_GoldRew DEFAULT (0),
        premium_pass_reward INT    NOT NULL CONSTRAINT DF_SP_PremRew DEFAULT (0),
        last_login          BIGINT NOT NULL CONSTRAINT DF_SP_Login DEFAULT (0),
        CONSTRAINT PK_IGC_SeasonPass PRIMARY KEY (character_id)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_SeasonPassMission', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_SeasonPassMission
    (
        character_id   INT NOT NULL,
        mission_type   INT NOT NULL,
        mission_index  INT NOT NULL,
        current_step   INT NOT NULL CONSTRAINT DF_SPM_Step DEFAULT (0),
        current_amount INT NOT NULL CONSTRAINT DF_SPM_Amt DEFAULT (0),
        CONSTRAINT PK_IGC_SeasonPassMission PRIMARY KEY (character_id, mission_type, mission_index)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_SeasonPassTicket', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_SeasonPassTicket
    (
        character_id  INT NOT NULL,
        ticket_count  INT NOT NULL CONSTRAINT DF_SPT_Cnt DEFAULT (0),
        special_point INT NOT NULL CONSTRAINT DF_SPT_Pt DEFAULT (0),
        CONSTRAINT PK_IGC_SeasonPassTicket PRIMARY KEY (character_id)
    );
END
GO

/* ---- Gens ---- */
IF OBJECT_ID(N'dbo.IGC_Gens', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_Gens
    (
        Name      VARCHAR(10) NOT NULL,
        Influence INT         NOT NULL CONSTRAINT DF_Gens_Inf DEFAULT (0),
        Points    INT         NOT NULL CONSTRAINT DF_Gens_Pts DEFAULT (0),
        [Class]   INT         NOT NULL CONSTRAINT DF_Gens_Cls DEFAULT (0),
        [Rank]    INT         NOT NULL CONSTRAINT DF_Gens_Rnk DEFAULT (0),
        Reward    INT         NOT NULL CONSTRAINT DF_Gens_Rew DEFAULT (0),
        CONSTRAINT PK_IGC_Gens PRIMARY KEY (Name)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_GensAbuse', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_GensAbuse
    (
        Name       VARCHAR(10) NOT NULL,
        TargetName VARCHAR(10) NOT NULL,
        KillCount  INT         NOT NULL CONSTRAINT DF_GA_Cnt DEFAULT (0),
        CONSTRAINT PK_IGC_GensAbuse PRIMARY KEY (Name, TargetName)
    );
END
GO

/* ---- Daily Reward & HuntPoint & Labyrinth & MonsterSoul ---- */
IF OBJECT_ID(N'dbo.IGC_DailyReward', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_DailyReward
    (
        id                INT            IDENTITY(1,1) NOT NULL,
        account_id        VARCHAR(10)    NOT NULL,
        current_day       INT            NOT NULL CONSTRAINT DF_DR_Day DEFAULT (1),
        current_month     INT            NOT NULL CONSTRAINT DF_DR_Month DEFAULT (1),
        daily_hours       INT            NOT NULL CONSTRAINT DF_DR_DHrs DEFAULT (0),
        online_hours      INT            NOT NULL CONSTRAINT DF_DR_OHrs DEFAULT (0),
        daily_reward_data VARBINARY(MAX) NULL,
        CONSTRAINT PK_IGC_DailyReward PRIMARY KEY (account_id)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_DailyRewardLog', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_DailyRewardLog
    (
        id               BIGINT      IDENTITY(1,1) NOT NULL,
        account_id       VARCHAR(10) NOT NULL,
        character_name   VARCHAR(10) NOT NULL,
        ip_address       VARCHAR(45) NOT NULL CONSTRAINT DF_DRL_IP DEFAULT (''),
        reward_level     INT         NOT NULL CONSTRAINT DF_DRL_Lvl DEFAULT (0),
        reward_type      INT         NOT NULL CONSTRAINT DF_DRL_Type DEFAULT (0),
        reward_give_date DATETIME    NOT NULL CONSTRAINT DF_DRL_Date DEFAULT (GETDATE()),
        CONSTRAINT PK_IGC_DailyRewardLog PRIMARY KEY (id)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_HuntPoint', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_HuntPoint
    (
        Name         VARCHAR(10)    NOT NULL,
        HuntPoint    INT            NOT NULL CONSTRAINT DF_HP_Pt DEFAULT (0),
        Monsters     INT            NOT NULL CONSTRAINT DF_HP_Mon DEFAULT (0),
        WeekMonsters INT            NOT NULL CONSTRAINT DF_HP_WMon DEFAULT (0),
        Inactive     INT            NOT NULL CONSTRAINT DF_HP_Inact DEFAULT (0),
        Quest        VARCHAR(1024)  NOT NULL CONSTRAINT DF_HP_Q DEFAULT (''),
        Buffs        VARCHAR(1024)  NOT NULL CONSTRAINT DF_HP_B DEFAULT (''),
        QuestState   VARBINARY(MAX) NULL,
        CONSTRAINT PK_IGC_HuntPoint PRIMARY KEY (Name)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_LabyrinthLeagueInfo', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_LabyrinthLeagueInfo
    (
        Id       INT NOT NULL CONSTRAINT DF_LLI_Id DEFAULT (1),
        CurMonth INT NOT NULL CONSTRAINT DF_LLI_Month DEFAULT (1),
        CONSTRAINT PK_IGC_LabyrinthLeagueInfo PRIMARY KEY (Id)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_LabyrinthLeagueUser', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_LabyrinthLeagueUser
    (
        AccountID    VARCHAR(10)    NOT NULL,
        Name         VARCHAR(10)    NOT NULL,
        [Class]      INT            NOT NULL CONSTRAINT DF_LLU_Cls DEFAULT (0),
        GroupLevel   INT            NOT NULL CONSTRAINT DF_LLU_GLvl DEFAULT (0),
        GroupNum     INT            NOT NULL CONSTRAINT DF_LLU_GNum DEFAULT (0),
        LeaguePoint  INT            NOT NULL CONSTRAINT DF_LLU_Pt DEFAULT (0),
        TodayClear   INT            NOT NULL CONSTRAINT DF_LLU_TC DEFAULT (0),
        VisitedFloor VARBINARY(MAX) NULL,
        CONSTRAINT PK_IGC_LabyrinthLeagueUser PRIMARY KEY (Name)
    );
END
ELSE
BEGIN
    IF COL_LENGTH(N'dbo.IGC_LabyrinthLeagueUser', N'Class') IS NULL
        ALTER TABLE dbo.IGC_LabyrinthLeagueUser ADD [Class] INT NOT NULL CONSTRAINT DF_LLU_Cls DEFAULT (0);
    IF COL_LENGTH(N'dbo.IGC_LabyrinthLeagueUser', N'TodayClear') IS NULL
        ALTER TABLE dbo.IGC_LabyrinthLeagueUser ADD TodayClear INT NOT NULL CONSTRAINT DF_LLU_TC DEFAULT (0);
END
GO

IF OBJECT_ID(N'dbo.IGC_LabyrinthUserInfo', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_LabyrinthUserInfo
    (
        AccountID     VARCHAR(10) NOT NULL,
        Name          VARCHAR(10) NOT NULL,
        DimensionLevel INT        NOT NULL CONSTRAINT DF_LUI_DLvl DEFAULT (1),
        Stage         INT         NOT NULL CONSTRAINT DF_LUI_Stg DEFAULT (0),
        ZoneIdx       INT         NOT NULL CONSTRAINT DF_LUI_Zone DEFAULT (0),
        LabScore      INT         NOT NULL CONSTRAINT DF_LUI_Score DEFAULT (0),
        PlayTime      BIGINT      NOT NULL CONSTRAINT DF_LUI_Time DEFAULT (0),
        VisitedFloor  VARBINARY(MAX) NULL,
        CONSTRAINT PK_IGC_LabyrinthUserInfo PRIMARY KEY (Name)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_LabyrinthLeagueLog', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_LabyrinthLeagueLog
    (
        Id         BIGINT      IDENTITY(1,1) NOT NULL,
        AccountID  VARCHAR(10) NOT NULL,
        Name       VARCHAR(10) NOT NULL,
        GroupLevel INT         NOT NULL CONSTRAINT DF_LLL_GLvl DEFAULT (0),
        GroupNum   INT         NOT NULL CONSTRAINT DF_LLL_GNum DEFAULT (0),
        Floor      INT         NOT NULL CONSTRAINT DF_LLL_Floor DEFAULT (0),
        Score      INT         NOT NULL CONSTRAINT DF_LLL_Score DEFAULT (0),
        LogDate    DATETIME    NOT NULL CONSTRAINT DF_LLL_Date DEFAULT (GETDATE()),
        CONSTRAINT PK_IGC_LabyrinthLeagueLog PRIMARY KEY (Id)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_MonsterSoul_Config', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_MonsterSoul_Config
    (
        Id                 INT    NOT NULL CONSTRAINT DF_MSC_Id DEFAULT (1),
        NextResetTime      BIGINT NOT NULL CONSTRAINT DF_MSC_Reset DEFAULT (0),
        Level1MonsterType1 INT    NOT NULL CONSTRAINT DF_MSC_11 DEFAULT (0),
        Level1MonsterType2 INT    NOT NULL CONSTRAINT DF_MSC_12 DEFAULT (0),
        Level1MonsterType3 INT    NOT NULL CONSTRAINT DF_MSC_13 DEFAULT (0),
        Level1MonsterType4 INT    NOT NULL CONSTRAINT DF_MSC_14 DEFAULT (0),
        Level2MonsterType1 INT    NOT NULL CONSTRAINT DF_MSC_21 DEFAULT (0),
        Level2MonsterType2 INT    NOT NULL CONSTRAINT DF_MSC_22 DEFAULT (0),
        Level2MonsterType3 INT    NOT NULL CONSTRAINT DF_MSC_23 DEFAULT (0),
        Level2MonsterType4 INT    NOT NULL CONSTRAINT DF_MSC_24 DEFAULT (0),
        Level3MonsterType1 INT    NOT NULL CONSTRAINT DF_MSC_31 DEFAULT (0),
        Level3MonsterType2 INT    NOT NULL CONSTRAINT DF_MSC_32 DEFAULT (0),
        Level3MonsterType3 INT    NOT NULL CONSTRAINT DF_MSC_33 DEFAULT (0),
        Level3MonsterType4 INT    NOT NULL CONSTRAINT DF_MSC_34 DEFAULT (0),
        Level4MonsterType1 INT    NOT NULL CONSTRAINT DF_MSC_41 DEFAULT (0),
        Level4MonsterType2 INT    NOT NULL CONSTRAINT DF_MSC_42 DEFAULT (0),
        Level4MonsterType3 INT    NOT NULL CONSTRAINT DF_MSC_43 DEFAULT (0),
        Level4MonsterType4 INT    NOT NULL CONSTRAINT DF_MSC_44 DEFAULT (0),
        Level5MonsterType1 INT    NOT NULL CONSTRAINT DF_MSC_51 DEFAULT (0),
        Level5MonsterType2 INT    NOT NULL CONSTRAINT DF_MSC_52 DEFAULT (0),
        Level5MonsterType3 INT    NOT NULL CONSTRAINT DF_MSC_53 DEFAULT (0),
        Level5MonsterType4 INT    NOT NULL CONSTRAINT DF_MSC_54 DEFAULT (0),
        CONSTRAINT PK_IGC_MonsterSoul_Config PRIMARY KEY (Id)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_MonsterSoul_ItemBuyLimit', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_MonsterSoul_ItemBuyLimit', N'Name') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_MonsterSoul_ItemBuyLimit) DROP TABLE dbo.IGC_MonsterSoul_ItemBuyLimit;');
GO
IF OBJECT_ID(N'dbo.IGC_MonsterSoul_ItemBuyLimit', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_MonsterSoul_ItemBuyLimit
    (
        Name               VARCHAR(10) NOT NULL,
        AvailablePurchases INT         NOT NULL CONSTRAINT DF_MSIBL_Avail DEFAULT (0),
        CONSTRAINT PK_IGC_MonsterSoul_ItemBuyLimit PRIMARY KEY (Name)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_MonsterSoulConverter', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_MonsterSoulConverter', N'SerialCode') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_MonsterSoulConverter) DROP TABLE dbo.IGC_MonsterSoulConverter;');
GO
IF OBJECT_ID(N'dbo.IGC_MonsterSoulConverter', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_MonsterSoulConverter
    (
        Name              VARCHAR(10) NOT NULL,
        ItemCode          INT         NOT NULL,
        ItemStatus        TINYINT     NOT NULL CONSTRAINT DF_MSConv_Stat DEFAULT (0),
        SerialCode        BIGINT      NOT NULL,
        ConverterLevel    INT         NOT NULL CONSTRAINT DF_MSConv_Lvl DEFAULT (0),
        LeftDate          INT         NOT NULL CONSTRAINT DF_MSConv_Left DEFAULT (0),
        ExpireDateConvert BIGINT      NOT NULL CONSTRAINT DF_MSConv_Exp DEFAULT (0),
        GainType1         INT         NOT NULL CONSTRAINT DF_MSConv_GT1 DEFAULT (-1),
        GainCount1        INT         NOT NULL CONSTRAINT DF_MSConv_GC1 DEFAULT (0),
        GainType2         INT         NOT NULL CONSTRAINT DF_MSConv_GT2 DEFAULT (-1),
        GainCount2        INT         NOT NULL CONSTRAINT DF_MSConv_GC2 DEFAULT (0),
        GainType3         INT         NOT NULL CONSTRAINT DF_MSConv_GT3 DEFAULT (-1),
        GainCount3        INT         NOT NULL CONSTRAINT DF_MSConv_GC3 DEFAULT (0),
        GainType4         INT         NOT NULL CONSTRAINT DF_MSConv_GT4 DEFAULT (-1),
        GainCount4        INT         NOT NULL CONSTRAINT DF_MSConv_GC4 DEFAULT (0),
        CONSTRAINT PK_IGC_MonsterSoulConverter PRIMARY KEY (Name, ItemCode, SerialCode)
    );
END
GO

/* ---- Quests, Stats, Reset, Gremory, Period, LuckyItem, Mine, Rummy ---- */
IF OBJECT_ID(N'dbo.EG_QuestSystem', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.EG_QuestSystem
    (
        character_id INT NOT NULL,
        QuestIndex   INT NOT NULL,
        QuestState   INT NOT NULL CONSTRAINT DF_EGQ_State DEFAULT (0),
        QuestStat    INT NOT NULL CONSTRAINT DF_EGQ_Stat DEFAULT (0),
        QuestVar     INT NOT NULL CONSTRAINT DF_EGQ_Var DEFAULT (0),
        CONSTRAINT PK_EG_QuestSystem PRIMARY KEY (character_id, QuestIndex)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_CustomQuestData', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_CustomQuestData
    (
        CharacterID INT           NOT NULL,
        Questid     INT           NOT NULL,
        [State]     INT           NOT NULL CONSTRAINT DF_CQD_State DEFAULT (0),
        [Count]     INT           NOT NULL CONSTRAINT DF_CQD_Cnt DEFAULT (0),
        SavePoints  VARCHAR(1024) NOT NULL CONSTRAINT DF_CQD_SP DEFAULT (''),
        CONSTRAINT PK_IGC_CustomQuestData PRIMARY KEY (CharacterID, Questid)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_ClassQuest_MonsterKill', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_ClassQuest_MonsterKill', N'MonsterIndex_1') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_ClassQuest_MonsterKill) DROP TABLE dbo.IGC_ClassQuest_MonsterKill;');
GO
IF OBJECT_ID(N'dbo.IGC_ClassQuest_MonsterKill', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_ClassQuest_MonsterKill
    (
        CharacterName      VARCHAR(10) NOT NULL,
        QuestIndex         INT         NOT NULL CONSTRAINT DF_CQMK_Q DEFAULT (0),
        MonsterIndex_1     INT         NOT NULL CONSTRAINT DF_CQMK_MI1 DEFAULT (0),
        MonsterKillCount_1 INT         NOT NULL CONSTRAINT DF_CQMK_MC1 DEFAULT (0),
        MonsterIndex_2     INT         NOT NULL CONSTRAINT DF_CQMK_MI2 DEFAULT (0),
        MonsterKillCount_2 INT         NOT NULL CONSTRAINT DF_CQMK_MC2 DEFAULT (0),
        MonsterIndex_3     INT         NOT NULL CONSTRAINT DF_CQMK_MI3 DEFAULT (0),
        MonsterKillCount_3 INT         NOT NULL CONSTRAINT DF_CQMK_MC3 DEFAULT (0),
        MonsterIndex_4     INT         NOT NULL CONSTRAINT DF_CQMK_MI4 DEFAULT (0),
        MonsterKillCount_4 INT         NOT NULL CONSTRAINT DF_CQMK_MC4 DEFAULT (0),
        MonsterIndex_5     INT         NOT NULL CONSTRAINT DF_CQMK_MI5 DEFAULT (0),
        MonsterKillCount_5 INT         NOT NULL CONSTRAINT DF_CQMK_MC5 DEFAULT (0),
        CONSTRAINT PK_IGC_ClassQuest_MonsterKill PRIMARY KEY (CharacterName)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_MonsterKillCount', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_MonsterKillCount
    (
        CharacterId INT NOT NULL,
        monster_id  INT NOT NULL,
        kill_count  INT NOT NULL CONSTRAINT DF_MKC_Cnt DEFAULT (0),
        CONSTRAINT PK_IGC_MonsterKillCount PRIMARY KEY (CharacterId, monster_id)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_AnniversaryQuestInfo', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_AnniversaryQuestInfo
    (
        AccountID      VARCHAR(10) NOT NULL,
        QuestIndex     INT         NOT NULL,
        ObjectiveCount INT         NOT NULL CONSTRAINT DF_AQI_Cnt DEFAULT (0),
        CONSTRAINT PK_IGC_AnniversaryQuestInfo PRIMARY KEY (AccountID, QuestIndex)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_AnniversaryRewardInfo', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_AnniversaryRewardInfo
    (
        AccountID    VARCHAR(10) NOT NULL,
        EventLevel   INT         NOT NULL,
        RewardStatus INT         NOT NULL CONSTRAINT DF_ARI_Stat DEFAULT (0),
        CONSTRAINT PK_IGC_AnniversaryRewardInfo PRIMARY KEY (AccountID, EventLevel)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_GuideQuestInfo', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_GuideQuestInfo', N'CharacterId') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_GuideQuestInfo) DROP TABLE dbo.IGC_GuideQuestInfo;');
GO
IF OBJECT_ID(N'dbo.IGC_GuideQuestInfo', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_GuideQuestInfo
    (
        CharacterId INT    NOT NULL,
        quest_id    INT    NOT NULL,
        [count]     INT    NOT NULL CONSTRAINT DF_GQI_Cnt DEFAULT (0),
        [state]     INT    NOT NULL CONSTRAINT DF_GQI_State DEFAULT (0),
        [date]      BIGINT NOT NULL CONSTRAINT DF_GQI_Date DEFAULT (0),
        CONSTRAINT PK_IGC_GuideQuestInfo PRIMARY KEY (CharacterId, quest_id)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_MuQuestInfo', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_MuQuestInfo', N'CharacterId') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_MuQuestInfo) DROP TABLE dbo.IGC_MuQuestInfo;');
GO
IF OBJECT_ID(N'dbo.IGC_MuQuestInfo', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_MuQuestInfo
    (
        CharacterId INT    NOT NULL,
        quest_id    INT    NOT NULL,
        [state]     INT    NOT NULL CONSTRAINT DF_MQI_State DEFAULT (0),
        objective   INT    NOT NULL CONSTRAINT DF_MQI_Obj DEFAULT (0),
        [date]      BIGINT NOT NULL CONSTRAINT DF_MQI_Date DEFAULT (0),
        CONSTRAINT PK_IGC_MuQuestInfo PRIMARY KEY (CharacterId, quest_id)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_StatsSystem', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_StatsSystem
    (
        Id      INT         IDENTITY(1,1) NOT NULL,
        Name    VARCHAR(10) NOT NULL,
        Section INT         NOT NULL CONSTRAINT DF_SS_Sec DEFAULT (0),
        [Count] INT         NOT NULL CONSTRAINT DF_SS_Cnt DEFAULT (0),
        Awarded INT         NOT NULL CONSTRAINT DF_SS_Awd DEFAULT (0),
        CONSTRAINT PK_IGC_StatsSystem PRIMARY KEY (Id)
    );

    CREATE INDEX IX_IGC_StatsSystem_Name ON dbo.IGC_StatsSystem (Name, Section);
END
GO

IF OBJECT_ID(N'dbo.IGC_GrandResetReward', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_GrandResetReward
    (
        character_id INT NOT NULL,
        strength     INT NOT NULL CONSTRAINT DF_GRR_Str DEFAULT (0),
        dexterity    INT NOT NULL CONSTRAINT DF_GRR_Dex DEFAULT (0),
        vitality     INT NOT NULL CONSTRAINT DF_GRR_Vit DEFAULT (0),
        energy       INT NOT NULL CONSTRAINT DF_GRR_Ene DEFAULT (0),
        allstats     INT NOT NULL CONSTRAINT DF_GRR_All DEFAULT (0),
        bonuscoin    INT NOT NULL CONSTRAINT DF_GRR_Coin DEFAULT (0),
        CONSTRAINT PK_IGC_GrandResetReward PRIMARY KEY (character_id)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_ResetInfo', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_ResetInfo', N'CharacterId') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_ResetInfo) DROP TABLE dbo.IGC_ResetInfo;');
GO
IF OBJECT_ID(N'dbo.IGC_ResetInfo', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_ResetInfo
    (
        CharacterId  INT NOT NULL,
        resets_today INT NOT NULL CONSTRAINT DF_RI_Today DEFAULT (0),
        CONSTRAINT PK_IGC_ResetInfo PRIMARY KEY (CharacterId)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_AutoStat', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_AutoStat
    (
        CharacterId      INT     NOT NULL,
        enabled          TINYINT NOT NULL CONSTRAINT DF_AS_En DEFAULT (0),
        percentage       TINYINT NOT NULL CONSTRAINT DF_AS_Pct DEFAULT (0),
        stop_at_target   TINYINT NOT NULL CONSTRAINT DF_AS_Stop DEFAULT (0),
        free_points_min  INT     NOT NULL CONSTRAINT DF_AS_Min DEFAULT (0),
        strength_val     INT     NOT NULL CONSTRAINT DF_AS_SV DEFAULT (0),
        dexterity_val    INT     NOT NULL CONSTRAINT DF_AS_DV DEFAULT (0),
        vitality_val     INT     NOT NULL CONSTRAINT DF_AS_VV DEFAULT (0),
        energy_val       INT     NOT NULL CONSTRAINT DF_AS_EV DEFAULT (0),
        command_val      INT     NOT NULL CONSTRAINT DF_AS_CV DEFAULT (0),
        strength_target  INT     NOT NULL CONSTRAINT DF_AS_ST DEFAULT (0),
        dexterity_target INT     NOT NULL CONSTRAINT DF_AS_DT DEFAULT (0),
        vitality_target  INT     NOT NULL CONSTRAINT DF_AS_VT DEFAULT (0),
        energy_target    INT     NOT NULL CONSTRAINT DF_AS_ET DEFAULT (0),
        command_target   INT     NOT NULL CONSTRAINT DF_AS_CT DEFAULT (0),
        CONSTRAINT PK_IGC_AutoStat PRIMARY KEY (CharacterId)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_GremoryCase', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_GremoryCase
    (
        Id          BIGINT         IDENTITY(1,1) NOT NULL,
        AccountID   VARCHAR(10)    NOT NULL,
        Name        VARCHAR(10)    NOT NULL CONSTRAINT DF_GC_Name DEFAULT (''),
        StorageType TINYINT        NOT NULL CONSTRAINT DF_GC_SType DEFAULT (0),
        RewardSource TINYINT       NOT NULL CONSTRAINT DF_GC_Src DEFAULT (0),
        ItemGUID    BIGINT         NOT NULL CONSTRAINT DF_GC_GUID DEFAULT (0),
        AuthCode    INT            NOT NULL CONSTRAINT DF_GC_Auth DEFAULT (0),
        ItemType    INT            NOT NULL CONSTRAINT DF_GC_IType DEFAULT (0),
        ItemIndex   INT            NOT NULL CONSTRAINT DF_GC_IIdx DEFAULT (0),
        ItemLevel   TINYINT        NOT NULL CONSTRAINT DF_GC_ILvl DEFAULT (0),
        ItemDur     TINYINT        NOT NULL CONSTRAINT DF_GC_IDur DEFAULT (0),
        ItemSkill   TINYINT        NOT NULL CONSTRAINT DF_GC_ISkill DEFAULT (0),
        ItemLuck    TINYINT        NOT NULL CONSTRAINT DF_GC_ILuck DEFAULT (0),
        ItemOpt     TINYINT        NOT NULL CONSTRAINT DF_GC_IOpt DEFAULT (0),
        ItemExc     TINYINT        NOT NULL CONSTRAINT DF_GC_IExc DEFAULT (0),
        ItemSet     TINYINT        NOT NULL CONSTRAINT DF_GC_ISet DEFAULT (0),
        ItemJoH     TINYINT        NOT NULL CONSTRAINT DF_GC_IJoH DEFAULT (0),
        ItemOptEx   TINYINT        NOT NULL CONSTRAINT DF_GC_IOptEx DEFAULT (0),
        ItemSocket  VARBINARY(16)  NULL,
        ItemBonus   TINYINT        NOT NULL CONSTRAINT DF_GC_IBonus DEFAULT (255),
        NewOpt      INT            NOT NULL CONSTRAINT DF_GC_NewOpt DEFAULT (0),
        SocketOpt1  TINYINT        NOT NULL CONSTRAINT DF_GC_Sock1 DEFAULT (255),
        SocketOpt2  TINYINT        NOT NULL CONSTRAINT DF_GC_Sock2 DEFAULT (255),
        SocketOpt3  TINYINT        NOT NULL CONSTRAINT DF_GC_Sock3 DEFAULT (255),
        SocketOpt4  TINYINT        NOT NULL CONSTRAINT DF_GC_Sock4 DEFAULT (255),
        SocketOpt5  TINYINT        NOT NULL CONSTRAINT DF_GC_Sock5 DEFAULT (255),
        OptSlot1    TINYINT        NOT NULL CONSTRAINT DF_GC_OptS1 DEFAULT (255),
        OptSlot2    TINYINT        NOT NULL CONSTRAINT DF_GC_OptS2 DEFAULT (255),
        OptSlot3    TINYINT        NOT NULL CONSTRAINT DF_GC_OptS3 DEFAULT (255),
        Serial      BIGINT         NOT NULL CONSTRAINT DF_GC_Serial DEFAULT (0),
        RecvExpirePeriod BIGINT    NOT NULL CONSTRAINT DF_GC_RecvExpP DEFAULT (0),
        ItemExpirePeriod BIGINT    NOT NULL CONSTRAINT DF_GC_ItemExpP DEFAULT (0),
        ItemSerial  BIGINT         NOT NULL CONSTRAINT DF_GC_Ser DEFAULT (0),
        ReceiveDate BIGINT         NOT NULL CONSTRAINT DF_GC_Recv DEFAULT (0),
        ExpireDate  BIGINT         NOT NULL CONSTRAINT DF_GC_Exp DEFAULT (0),
        ItemExpireDate BIGINT      NOT NULL CONSTRAINT DF_GC_ItemExp DEFAULT (0),
        UsedFlag    TINYINT        NOT NULL CONSTRAINT DF_GC_Used DEFAULT (0),
        CONSTRAINT PK_IGC_GremoryCase PRIMARY KEY (Id)
    );

    CREATE INDEX IX_IGC_GremoryCase_Acc ON dbo.IGC_GremoryCase (AccountID, Name, StorageType, UsedFlag);
END
GO

IF COL_LENGTH(N'dbo.IGC_GremoryCase', N'NewOpt') IS NULL
    ALTER TABLE dbo.IGC_GremoryCase ADD NewOpt INT NOT NULL CONSTRAINT DF_GC_NewOpt DEFAULT (0);
IF COL_LENGTH(N'dbo.IGC_GremoryCase', N'SocketOpt1') IS NULL
    ALTER TABLE dbo.IGC_GremoryCase ADD SocketOpt1 TINYINT NOT NULL CONSTRAINT DF_GC_Sock1 DEFAULT (255);
IF COL_LENGTH(N'dbo.IGC_GremoryCase', N'SocketOpt2') IS NULL
    ALTER TABLE dbo.IGC_GremoryCase ADD SocketOpt2 TINYINT NOT NULL CONSTRAINT DF_GC_Sock2 DEFAULT (255);
IF COL_LENGTH(N'dbo.IGC_GremoryCase', N'SocketOpt3') IS NULL
    ALTER TABLE dbo.IGC_GremoryCase ADD SocketOpt3 TINYINT NOT NULL CONSTRAINT DF_GC_Sock3 DEFAULT (255);
IF COL_LENGTH(N'dbo.IGC_GremoryCase', N'SocketOpt4') IS NULL
    ALTER TABLE dbo.IGC_GremoryCase ADD SocketOpt4 TINYINT NOT NULL CONSTRAINT DF_GC_Sock4 DEFAULT (255);
IF COL_LENGTH(N'dbo.IGC_GremoryCase', N'SocketOpt5') IS NULL
    ALTER TABLE dbo.IGC_GremoryCase ADD SocketOpt5 TINYINT NOT NULL CONSTRAINT DF_GC_Sock5 DEFAULT (255);
IF COL_LENGTH(N'dbo.IGC_GremoryCase', N'OptSlot1') IS NULL
    ALTER TABLE dbo.IGC_GremoryCase ADD OptSlot1 TINYINT NOT NULL CONSTRAINT DF_GC_OptS1 DEFAULT (255);
IF COL_LENGTH(N'dbo.IGC_GremoryCase', N'OptSlot2') IS NULL
    ALTER TABLE dbo.IGC_GremoryCase ADD OptSlot2 TINYINT NOT NULL CONSTRAINT DF_GC_OptS2 DEFAULT (255);
IF COL_LENGTH(N'dbo.IGC_GremoryCase', N'OptSlot3') IS NULL
    ALTER TABLE dbo.IGC_GremoryCase ADD OptSlot3 TINYINT NOT NULL CONSTRAINT DF_GC_OptS3 DEFAULT (255);
IF COL_LENGTH(N'dbo.IGC_GremoryCase', N'Serial') IS NULL
    ALTER TABLE dbo.IGC_GremoryCase ADD Serial BIGINT NOT NULL CONSTRAINT DF_GC_Serial DEFAULT (0);
IF COL_LENGTH(N'dbo.IGC_GremoryCase', N'RecvExpirePeriod') IS NULL
    ALTER TABLE dbo.IGC_GremoryCase ADD RecvExpirePeriod BIGINT NOT NULL CONSTRAINT DF_GC_RecvExpP DEFAULT (0);
IF COL_LENGTH(N'dbo.IGC_GremoryCase', N'ItemExpirePeriod') IS NULL
    ALTER TABLE dbo.IGC_GremoryCase ADD ItemExpirePeriod BIGINT NOT NULL CONSTRAINT DF_GC_ItemExpP DEFAULT (0);
IF COL_LENGTH(N'dbo.IGC_GremoryCase', N'ItemExpireDate') IS NULL
    ALTER TABLE dbo.IGC_GremoryCase ADD ItemExpireDate BIGINT NOT NULL CONSTRAINT DF_GC_ItemExp DEFAULT (0);
GO

IF OBJECT_ID(N'dbo.IGC_PeriodItem', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_PeriodItem', N'SerialCode') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_PeriodItem) DROP TABLE dbo.IGC_PeriodItem;');
GO
IF OBJECT_ID(N'dbo.IGC_PeriodItem', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_PeriodItem
    (
        Id                BIGINT      IDENTITY(1,1) NOT NULL,
        UserGUID          INT         NOT NULL CONSTRAINT DF_PI_UG DEFAULT (0),
        Name              VARCHAR(10) NOT NULL,
        ItemType          TINYINT     NOT NULL CONSTRAINT DF_PI_Type DEFAULT (0),
        ItemCode          INT         NOT NULL CONSTRAINT DF_PI_Code DEFAULT (0),
        OptionType        TINYINT     NOT NULL CONSTRAINT DF_PI_OptType DEFAULT (0),
        EffectType1       TINYINT     NOT NULL CONSTRAINT DF_PI_Eff1 DEFAULT (0),
        EffectType2       TINYINT     NOT NULL CONSTRAINT DF_PI_Eff2 DEFAULT (0),
        SerialCode        BIGINT      NOT NULL CONSTRAINT DF_PI_Ser DEFAULT (0),
        Duration          INT         NOT NULL CONSTRAINT DF_PI_Dur DEFAULT (0),
        BuyDateConvert    BIGINT      NOT NULL CONSTRAINT DF_PI_Buy DEFAULT (0),
        ExpireDateConvert BIGINT      NOT NULL CONSTRAINT DF_PI_Exp DEFAULT (0),
        UsedInfo          TINYINT     NOT NULL CONSTRAINT DF_PI_Used DEFAULT (1),
        CONSTRAINT PK_IGC_PeriodItem PRIMARY KEY (Id)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_PeriodBuff', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_PeriodBuff
    (
        Name       VARCHAR(10) NOT NULL,
        BuffIndex  INT         NOT NULL,
        EffectType1 INT        NOT NULL CONSTRAINT DF_PB_ET1 DEFAULT (0),
        EffectValue1 INT       NOT NULL CONSTRAINT DF_PB_EV1 DEFAULT (0),
        EffectType2 INT        NOT NULL CONSTRAINT DF_PB_ET2 DEFAULT (0),
        EffectValue2 INT       NOT NULL CONSTRAINT DF_PB_EV2 DEFAULT (0),
        Duration   INT         NOT NULL CONSTRAINT DF_PB_Dur DEFAULT (0),
        ExpireDate BIGINT      NOT NULL CONSTRAINT DF_PB_Exp DEFAULT (0),
        CONSTRAINT PK_IGC_PeriodBuff PRIMARY KEY (Name, BuffIndex)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_LuckyItem', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_LuckyItem', N'DurabilitySmall') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_LuckyItem) DROP TABLE dbo.IGC_LuckyItem;');
GO
IF OBJECT_ID(N'dbo.IGC_LuckyItem', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_LuckyItem
    (
        UserGuid        INT         NOT NULL CONSTRAINT DF_LI_UG DEFAULT (0),
        Name            VARCHAR(10) NOT NULL,
        ItemCode        INT         NOT NULL CONSTRAINT DF_LI_Code DEFAULT (0),
        ItemSerial      BIGINT      NOT NULL,
        DurabilitySmall INT         NOT NULL CONSTRAINT DF_LI_Dur DEFAULT (0),
        CONSTRAINT PK_IGC_LuckyItem PRIMARY KEY (Name, ItemCode, ItemSerial)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_MineSystem', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_MineSystem
    (
        Name        VARCHAR(10) NOT NULL,
        TwinkleType INT         NOT NULL CONSTRAINT DF_Mine_Type DEFAULT (0),
        CurrentStage INT        NOT NULL CONSTRAINT DF_Mine_Stg DEFAULT (0),
        CONSTRAINT PK_IGC_MineSystem PRIMARY KEY (Name)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_MuRummy', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_MuRummy', N'mSequence') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_MuRummy) DROP TABLE dbo.IGC_MuRummy;');
GO
IF OBJECT_ID(N'dbo.IGC_MuRummy', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_MuRummy
    (
        AccountID VARCHAR(10) NOT NULL,
        Name      VARCHAR(10) NOT NULL,
        mSequence INT         NOT NULL,
        mColor    INT         NOT NULL CONSTRAINT DF_MR_Color DEFAULT (0),
        mNumber   INT         NOT NULL CONSTRAINT DF_MR_Num DEFAULT (0),
        mPosition INT         NOT NULL CONSTRAINT DF_MR_Slot DEFAULT (0),
        mStatus   INT         NOT NULL CONSTRAINT DF_MR_Stat DEFAULT (0),
        CONSTRAINT PK_IGC_MuRummy PRIMARY KEY (AccountID, Name, mSequence)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_MuRummyInfo', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_MuRummyInfo', N'mTotalScore') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_MuRummyInfo) DROP TABLE dbo.IGC_MuRummyInfo;');
GO
IF OBJECT_ID(N'dbo.IGC_MuRummyInfo', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_MuRummyInfo
    (
        AccountID   VARCHAR(10) NOT NULL,
        Name        VARCHAR(10) NOT NULL,
        mTotalScore INT         NOT NULL CONSTRAINT DF_MRI_Score DEFAULT (0),
        mGameType   INT         NOT NULL CONSTRAINT DF_MRI_Type DEFAULT (0),
        mSPUseCnt   INT         NOT NULL CONSTRAINT DF_MRI_SCnt DEFAULT (0),
        CONSTRAINT PK_IGC_MuRummyInfo PRIMARY KEY (AccountID, Name)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_MuRummyLog', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_MuRummyLog
    (
        Id        BIGINT      IDENTITY(1,1) NOT NULL,
        AccountID VARCHAR(10) NOT NULL,
        Name      VARCHAR(10) NOT NULL,
        Score     INT         NOT NULL CONSTRAINT DF_MRL_Score DEFAULT (0),
        LogDate   DATETIME    NOT NULL CONSTRAINT DF_MRL_Date DEFAULT (GETDATE()),
        CONSTRAINT PK_IGC_MuRummyLog PRIMARY KEY (Id)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_ItemBank', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_ItemBank', N'CharacterID') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_ItemBank) DROP TABLE dbo.IGC_ItemBank;');
GO
IF OBJECT_ID(N'dbo.IGC_ItemBank', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_ItemBank
    (
        CharacterID    INT NOT NULL,
        bank_type      INT NOT NULL,
        bank_level     INT NOT NULL CONSTRAINT DF_IB_Lvl DEFAULT (0),
        cur_item_count INT NOT NULL CONSTRAINT DF_IB_Cnt DEFAULT (0),
        CONSTRAINT PK_IGC_ItemBank PRIMARY KEY (CharacterID, bank_type)
    );
END
GO

/* ---- Events, ArcaBattle, IceWind, CCF, DSF, ITL, HuntingRecord, Matching ---- */
IF OBJECT_ID(N'dbo.IGC_ARCA_BATTLE_GUILDMARK_REG', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_ARCA_BATTLE_GUILDMARK_REG
    (
        G_Number INT         NOT NULL,
        G_Name   VARCHAR(8)  NOT NULL CONSTRAINT DF_ABGM_Name DEFAULT (''),
        G_Master VARCHAR(10) NOT NULL CONSTRAINT DF_ABGM_Master DEFAULT (''),
        MarkCnt  INT         NOT NULL CONSTRAINT DF_ABGM_Cnt DEFAULT (0),
        RegDate  DATETIME    NOT NULL CONSTRAINT DF_ABGM_Date DEFAULT (GETDATE()),
        CONSTRAINT PK_IGC_ARCA_BATTLE_GUILDMARK_REG PRIMARY KEY (G_Number)
    );
END
ELSE IF COL_LENGTH(N'dbo.IGC_ARCA_BATTLE_GUILDMARK_REG', N'G_Master') IS NULL
    ALTER TABLE dbo.IGC_ARCA_BATTLE_GUILDMARK_REG ADD G_Master VARCHAR(10) NOT NULL CONSTRAINT DF_ABGM_Master DEFAULT ('');
GO

IF OBJECT_ID(N'dbo.IGC_ARCA_BATTLE_GUILD', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_ARCA_BATTLE_GUILD
    (
        G_Number     INT         NOT NULL,
        G_Name       VARCHAR(8)  NOT NULL,
        MasterName   VARCHAR(10) NOT NULL CONSTRAINT DF_ABG_Master DEFAULT (''),
        MemberCount  INT         NOT NULL CONSTRAINT DF_ABG_MCnt DEFAULT (0),
        ObeliskIndex INT         NOT NULL CONSTRAINT DF_ABG_Ob DEFAULT (0),
        CONSTRAINT PK_IGC_ARCA_BATTLE_GUILD PRIMARY KEY (G_Number)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_ARCA_BATTLE_MEMBER', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_ARCA_BATTLE_MEMBER', N'CharName') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_ARCA_BATTLE_MEMBER) DROP TABLE dbo.IGC_ARCA_BATTLE_MEMBER;');
GO
IF OBJECT_ID(N'dbo.IGC_ARCA_BATTLE_MEMBER', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_ARCA_BATTLE_MEMBER
    (
        G_Name   VARCHAR(8)  NOT NULL CONSTRAINT DF_ABM_GName DEFAULT (''),
        G_Number INT         NOT NULL,
        CharName VARCHAR(10) NOT NULL,
        CONSTRAINT PK_IGC_ARCA_BATTLE_MEMBER PRIMARY KEY (CharName)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_ARCA_BATTLE_PROC', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_ARCA_BATTLE_PROC
    (
        ProcState INT      NOT NULL,
        UpdatedAt DATETIME NOT NULL CONSTRAINT DF_ABP_At DEFAULT (GETDATE()),
        CONSTRAINT PK_IGC_ARCA_BATTLE_PROC PRIMARY KEY (ProcState)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_ARCA_BATTLE_WIN_GUILD', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_ARCA_BATTLE_WIN_GUILD
    (
        ObeliskGroup   INT        NOT NULL,
        G_Number       INT        NOT NULL,
        G_Name         VARCHAR(8) NOT NULL,
        OuccupyObelisk INT        NOT NULL CONSTRAINT DF_ABWG_Occupy DEFAULT (0),
        WinDate        DATETIME   NOT NULL CONSTRAINT DF_ABWG_Date DEFAULT (GETDATE()),
        CONSTRAINT PK_IGC_ARCA_BATTLE_WIN_GUILD PRIMARY KEY (ObeliskGroup)
    );
END
ELSE IF COL_LENGTH(N'dbo.IGC_ARCA_BATTLE_WIN_GUILD', N'OuccupyObelisk') IS NULL
    ALTER TABLE dbo.IGC_ARCA_BATTLE_WIN_GUILD ADD OuccupyObelisk INT NOT NULL CONSTRAINT DF_ABWG_Occupy DEFAULT (0);
GO

IF OBJECT_ID(N'dbo.IGC_IceWind_Data', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_IceWind_Data
    (
        Id               INT      NOT NULL CONSTRAINT DF_IWD_Id DEFAULT (1),
        OwnerGuildNumber INT      NOT NULL CONSTRAINT DF_IWD_Owner DEFAULT (0),
        CastleState      INT      NOT NULL CONSTRAINT DF_IWD_State DEFAULT (0),
        Occupied         INT      NOT NULL CONSTRAINT DF_IWD_Occ DEFAULT (0),
        LastSiegeDate    DATETIME NOT NULL CONSTRAINT DF_IWD_Date DEFAULT (GETDATE()),
        CONSTRAINT PK_IGC_IceWind_Data PRIMARY KEY (Id)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_IceWind_RegGuildList', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_IceWind_RegGuildList
    (
        guildnumber INT NOT NULL,
        [status]    INT NOT NULL CONSTRAINT DF_IWR_Stat DEFAULT (0),
        CONSTRAINT PK_IGC_IceWind_RegGuildList PRIMARY KEY (guildnumber)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_ChaosCastleFinal_Ranking', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_ChaosCastleFinal_Ranking
    (
        Id        INT         IDENTITY(1,1) NOT NULL,
        Name      VARCHAR(10) NOT NULL,
        AccountID VARCHAR(10) NOT NULL CONSTRAINT DF_CCFR_Acc DEFAULT (''),
        Point     INT         NOT NULL CONSTRAINT DF_CCFR_Pt DEFAULT (0),
        [Rank]    INT         NOT NULL CONSTRAINT DF_CCFR_Rnk DEFAULT (0),
        CONSTRAINT PK_IGC_ChaosCastleFinal_Ranking PRIMARY KEY (Id)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_ChaosCastleFinal_Scores', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_ChaosCastleFinal_Scores', N'CCFType') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_ChaosCastleFinal_Scores) DROP TABLE dbo.IGC_ChaosCastleFinal_Scores;');
GO
IF OBJECT_ID(N'dbo.IGC_ChaosCastleFinal_Scores', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_ChaosCastleFinal_Scores
    (
        Name      VARCHAR(10) NOT NULL,
        CCFType   INT         NOT NULL CONSTRAINT DF_CCFS_Type DEFAULT (0),
        CharClass INT         NOT NULL CONSTRAINT DF_CCFS_Cls DEFAULT (0),
        CharLevel INT         NOT NULL CONSTRAINT DF_CCFS_Lvl DEFAULT (0),
        CharExp   BIGINT      NOT NULL CONSTRAINT DF_CCFS_Exp DEFAULT (0),
        Point     INT         NOT NULL CONSTRAINT DF_CCFS_Pt DEFAULT (0),
        [Rank]    INT         NOT NULL CONSTRAINT DF_CCFS_Rnk DEFAULT (0),
        CONSTRAINT PK_IGC_ChaosCastleFinal_Scores PRIMARY KEY (Name, CCFType)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_DevilSquareFinal_Ranking', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_DevilSquareFinal_Ranking', N'UserName1') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_DevilSquareFinal_Ranking) DROP TABLE dbo.IGC_DevilSquareFinal_Ranking;');
GO
IF OBJECT_ID(N'dbo.IGC_DevilSquareFinal_Ranking', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_DevilSquareFinal_Ranking
    (
        Id          INT         IDENTITY(1,1) NOT NULL,
        AccountID1  VARCHAR(10) NOT NULL CONSTRAINT DF_DSFR_A1 DEFAULT (''),
        UserName1   VARCHAR(10) NOT NULL CONSTRAINT DF_DSFR_U1 DEFAULT (''),
        UserLevel1  INT         NOT NULL CONSTRAINT DF_DSFR_L1 DEFAULT (0),
        ServerCode1 INT         NOT NULL CONSTRAINT DF_DSFR_S1 DEFAULT (0),
        AccountID2  VARCHAR(10) NOT NULL CONSTRAINT DF_DSFR_A2 DEFAULT (''),
        UserName2   VARCHAR(10) NOT NULL CONSTRAINT DF_DSFR_U2 DEFAULT (''),
        UserLevel2  INT         NOT NULL CONSTRAINT DF_DSFR_L2 DEFAULT (0),
        ServerCode2 INT         NOT NULL CONSTRAINT DF_DSFR_S2 DEFAULT (0),
        Point       INT         NOT NULL CONSTRAINT DF_DSFR_Pt DEFAULT (0),
        DSFType     INT         NOT NULL CONSTRAINT DF_DSFR_Type DEFAULT (0),
        EnterCnt    INT         NOT NULL CONSTRAINT DF_DSFR_Ent DEFAULT (0),
        [Rank]      INT         NOT NULL CONSTRAINT DF_DSFR_Rnk DEFAULT (0),
        mYear       INT         NOT NULL CONSTRAINT DF_DSFR_Y DEFAULT (YEAR(GETDATE())),
        mMonth      INT         NOT NULL CONSTRAINT DF_DSFR_M DEFAULT (MONTH(GETDATE())),
        mDay        INT         NOT NULL CONSTRAINT DF_DSFR_D DEFAULT (DAY(GETDATE())),
        CONSTRAINT PK_IGC_DevilSquareFinal_Ranking PRIMARY KEY (Id)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_ITL_GuildRank', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_ITL_GuildRank
    (
        GuildName     VARCHAR(8) NOT NULL,
        ITLType       INT        NOT NULL CONSTRAINT DF_ITLG_Type DEFAULT (0),
        Win           INT        NOT NULL CONSTRAINT DF_ITLG_Win DEFAULT (0),
        Lose          INT        NOT NULL CONSTRAINT DF_ITLG_Lose DEFAULT (0),
        OccupiedCount INT        NOT NULL CONSTRAINT DF_ITLG_Occ DEFAULT (0),
        EnterCount    INT        NOT NULL CONSTRAINT DF_ITLG_Ent DEFAULT (0),
        Point         INT        NOT NULL CONSTRAINT DF_ITLG_Pt DEFAULT (0),
        [Rank]        INT        NOT NULL CONSTRAINT DF_ITLG_Rnk DEFAULT (0),
        CONSTRAINT PK_IGC_ITL_GuildRank PRIMARY KEY (GuildName, ITLType)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_ITL_UserRank', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_ITL_UserRank
    (
        Name              VARCHAR(10) NOT NULL,
        GuildName         VARCHAR(8)  NOT NULL CONSTRAINT DF_ITLU_G DEFAULT (''),
        ITLType           INT         NOT NULL CONSTRAINT DF_ITLU_Type DEFAULT (0),
        OccupiedCount     INT         NOT NULL CONSTRAINT DF_ITLU_Occ DEFAULT (0),
        KillPoint         INT         NOT NULL CONSTRAINT DF_ITLU_Kill DEFAULT (0),
        InvalidationCount INT         NOT NULL CONSTRAINT DF_ITLU_Inv DEFAULT (0),
        EnterCount        INT         NOT NULL CONSTRAINT DF_ITLU_Ent DEFAULT (0),
        Win               INT         NOT NULL CONSTRAINT DF_ITLU_Win DEFAULT (0),
        RewardFlag        TINYINT     NOT NULL CONSTRAINT DF_ITLU_Rew DEFAULT (0),
        CONSTRAINT PK_IGC_ITL_UserRank PRIMARY KEY (Name, ITLType)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_EventMapEnterLimit', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_EventMapEnterLimit
    (
        Name                  VARCHAR(10) NOT NULL,
        BloodCastle           INT         NOT NULL CONSTRAINT DF_EMEL_BC DEFAULT (0),
        ChaosCastle           INT         NOT NULL CONSTRAINT DF_EMEL_CC DEFAULT (0),
        DevilSquare           INT         NOT NULL CONSTRAINT DF_EMEL_DS DEFAULT (0),
        DoppelGanger          INT         NOT NULL CONSTRAINT DF_EMEL_DG DEFAULT (0),
        ImperialGuardian      INT         NOT NULL CONSTRAINT DF_EMEL_IG DEFAULT (0),
        IllusionTempleRenewal INT         NOT NULL CONSTRAINT DF_EMEL_ITR DEFAULT (0),
        BossBattle            INT         NOT NULL CONSTRAINT DF_EMEL_BB DEFAULT (0),
        Labyrinth             INT         NOT NULL CONSTRAINT DF_EMEL_Lab DEFAULT (0),
        CONSTRAINT PK_IGC_EventMapEnterLimit PRIMARY KEY (Name)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_BlessingBox_Character', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_BlessingBox_Character
    (
        Name         VARCHAR(10) NOT NULL,
        SpreadCount  INT         NOT NULL CONSTRAINT DF_BBC_Spread DEFAULT (0),
        SkillGetType INT         NOT NULL CONSTRAINT DF_BBC_SkillType DEFAULT (0),
        AcquireDate  DATETIME    NOT NULL CONSTRAINT DF_BBC_AcqDate DEFAULT (GETDATE()),
        AddedAt      DATETIME    NOT NULL CONSTRAINT DF_BBC_At DEFAULT (GETDATE()),
        CONSTRAINT PK_IGC_BlessingBox_Character PRIMARY KEY (Name)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_BlessingBox_Regen', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_BlessingBox_Regen', N'RegenMonster') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_BlessingBox_Regen) DROP TABLE dbo.IGC_BlessingBox_Regen;');
GO
IF OBJECT_ID(N'dbo.IGC_BlessingBox_Regen', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_BlessingBox_Regen
    (
        Id           INT     NOT NULL CONSTRAINT DF_BBR_Id DEFAULT (1),
        RegenMonster TINYINT NOT NULL CONSTRAINT DF_BBR_Mon DEFAULT (0),
        CONSTRAINT PK_IGC_BlessingBox_Regen PRIMARY KEY (Id)
    );
END
ELSE IF COL_LENGTH(N'dbo.IGC_BlessingBox_Regen', N'RegenMonster') IS NULL
    ALTER TABLE dbo.IGC_BlessingBox_Regen ADD RegenMonster TINYINT NOT NULL CONSTRAINT DF_BBR_Mon DEFAULT (0);
GO

IF OBJECT_ID(N'dbo.IGC_HuntingRecord', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_HuntingRecord', N'AccountID') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_HuntingRecord) DROP TABLE dbo.IGC_HuntingRecord;');
GO
IF OBJECT_ID(N'dbo.IGC_HuntingRecord', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_HuntingRecord
    (
        AccountID                VARCHAR(10) NOT NULL CONSTRAINT DF_HR_Acc DEFAULT (''),
        Name                     VARCHAR(10) NOT NULL,
        MapIndex                 INT         NOT NULL,
        mYear                    INT         NOT NULL,
        mMonth                   INT         NOT NULL,
        mDay                     INT         NOT NULL,
        CurrentLevel             INT         NOT NULL CONSTRAINT DF_HR_Lvl DEFAULT (0),
        HuntingAccrueSecond      INT         NOT NULL CONSTRAINT DF_HR_Sec DEFAULT (0),
        NormalAccrueDamage       BIGINT      NOT NULL CONSTRAINT DF_HR_NDmg DEFAULT (0),
        PentagramAccrueDamage    BIGINT      NOT NULL CONSTRAINT DF_HR_PDmg DEFAULT (0),
        HealAccrueValue          INT         NOT NULL CONSTRAINT DF_HR_Heal DEFAULT (0),
        MonsterKillCount         INT         NOT NULL CONSTRAINT DF_HR_Kill DEFAULT (0),
        BaseExp                  BIGINT      NOT NULL CONSTRAINT DF_HR_BExp DEFAULT (0),
        BonusExp                 BIGINT      NOT NULL CONSTRAINT DF_HR_BoExp DEFAULT (0),
        AccrueExp                BIGINT      NOT NULL CONSTRAINT DF_HR_AExp DEFAULT (0),
        [Class]                  INT         NOT NULL CONSTRAINT DF_HR_Cls DEFAULT (0),
        MaxNormalDamage          INT         NOT NULL CONSTRAINT DF_HR_MaxN DEFAULT (0),
        MinNormalDamage          INT         NOT NULL CONSTRAINT DF_HR_MinN DEFAULT (0),
        MaxPentagramDamage       INT         NOT NULL CONSTRAINT DF_HR_MaxP DEFAULT (0),
        MinPentagramDamage       INT         NOT NULL CONSTRAINT DF_HR_MinP DEFAULT (0),
        GetNormalAccrueDamage    INT         NOT NULL CONSTRAINT DF_HR_GetN DEFAULT (0),
        GetPentagramAccrueDamage INT         NOT NULL CONSTRAINT DF_HR_GetP DEFAULT (0),
        CONSTRAINT PK_IGC_HuntingRecord PRIMARY KEY (AccountID, Name, MapIndex, mYear, mMonth, mDay)
    );
END
ELSE IF COL_LENGTH(N'dbo.IGC_HuntingRecord', N'AccountID') IS NULL
    ALTER TABLE dbo.IGC_HuntingRecord ADD AccountID VARCHAR(10) NOT NULL CONSTRAINT DF_HR_Acc DEFAULT ('');
GO

IF OBJECT_ID(N'dbo.IGC_HuntingRecord_UserOpen', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_HuntingRecord_UserOpen
    (
        AccountID VARCHAR(10) NOT NULL,
        Name      VARCHAR(10) NOT NULL,
        UserOpen  TINYINT     NOT NULL CONSTRAINT DF_HRUO_Open DEFAULT (0),
        CONSTRAINT PK_IGC_HuntingRecord_UserOpen PRIMARY KEY (AccountID, Name)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_PartyMatching', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_PartyMatching', N'PartyLeaderName') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_PartyMatching) DROP TABLE dbo.IGC_PartyMatching;');
GO
IF OBJECT_ID(N'dbo.IGC_PartyMatching', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_PartyMatching
    (
        PartyLeaderName    VARCHAR(10) NOT NULL,
        Title              VARCHAR(40) NOT NULL CONSTRAINT DF_PM_Title DEFAULT (''),
        [PassWord]         VARCHAR(10) NOT NULL CONSTRAINT DF_PM_PW DEFAULT (''),
        MinLevel           INT         NOT NULL CONSTRAINT DF_PM_MinL DEFAULT (1),
        MaxLevel           INT         NOT NULL CONSTRAINT DF_PM_MaxL DEFAULT (1800),
        CurMemberCount     INT         NOT NULL CONSTRAINT DF_PM_MC DEFAULT (1),
        IsEnergyElfInParty TINYINT     NOT NULL CONSTRAINT DF_PM_IEElf DEFAULT (0),
        UsePassWord        TINYINT     NOT NULL CONSTRAINT DF_PM_UP DEFAULT (0),
        AcceptType         TINYINT     NOT NULL CONSTRAINT DF_PM_Acc DEFAULT (0),
        Channel            INT         NOT NULL CONSTRAINT DF_PM_Ch DEFAULT (0),
        GensType           TINYINT     NOT NULL CONSTRAINT DF_PM_Gens DEFAULT (0),
        EnergyElfRequire   TINYINT     NOT NULL CONSTRAINT DF_PM_ReqElf DEFAULT (0),
        LeaderLevel        INT         NOT NULL CONSTRAINT DF_PM_LLvl DEFAULT (1),
        LeaderClass        INT         NOT NULL CONSTRAINT DF_PM_LCls DEFAULT (0),
        CONSTRAINT PK_IGC_PartyMatching PRIMARY KEY (PartyLeaderName)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_PartyMatchingWait', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_PartyMatchingWait', N'MemberLevel') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_PartyMatchingWait) DROP TABLE dbo.IGC_PartyMatchingWait;');
GO
IF OBJECT_ID(N'dbo.IGC_PartyMatchingWait', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_PartyMatchingWait
    (
        LeaderName           VARCHAR(10) NOT NULL,
        MemberName           VARCHAR(10) NOT NULL,
        [Class]              INT         NOT NULL CONSTRAINT DF_PMW_Cls DEFAULT (0),
        MemberLevel          INT         NOT NULL CONSTRAINT DF_PMW_Lvl DEFAULT (1),
        DBNumber             INT         NOT NULL CONSTRAINT DF_PMW_DBN DEFAULT (0),
        MemberEnergyElf      TINYINT     NOT NULL CONSTRAINT DF_PMW_Elf DEFAULT (0),
        MemberMuHelperAssist TINYINT     NOT NULL CONSTRAINT DF_PMW_MHA DEFAULT (0),
        JoinType             INT         NOT NULL CONSTRAINT DF_PMW_JT DEFAULT (0),
        CONSTRAINT PK_IGC_PartyMatchingWait PRIMARY KEY (MemberName)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_PartyMatchingSettings', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_PartyMatchingSettings
    (
        Name             VARCHAR(10) NOT NULL,
        Title            VARCHAR(40) NOT NULL CONSTRAINT DF_PMS_Title DEFAULT (''),
        [PassWord]       VARCHAR(10) NOT NULL CONSTRAINT DF_PMS_PW DEFAULT (''),
        MinLevel         INT         NOT NULL CONSTRAINT DF_PMS_MinL DEFAULT (1),
        MaxLevel         INT         NOT NULL CONSTRAINT DF_PMS_MaxL DEFAULT (1800),
        UsePassWord      TINYINT     NOT NULL CONSTRAINT DF_PMS_UP DEFAULT (0),
        AcceptType       TINYINT     NOT NULL CONSTRAINT DF_PMS_Acc DEFAULT (0),
        EnergyElfRequire TINYINT     NOT NULL CONSTRAINT DF_PMS_ReqElf DEFAULT (0),
        CONSTRAINT PK_IGC_PartyMatchingSettings PRIMARY KEY (Name)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_PartyInfo', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_PartyInfo', N'LastUseDateConvert') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_PartyInfo) DROP TABLE dbo.IGC_PartyInfo;');
GO
IF OBJECT_ID(N'dbo.IGC_PartyInfo', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_PartyInfo
    (
        Id                 INT         IDENTITY(1,1) NOT NULL,
        LeaderName         VARCHAR(10) NOT NULL,
        Channel            INT         NOT NULL CONSTRAINT DF_PInfo_Ch DEFAULT (0),
        UserCount          INT         NOT NULL CONSTRAINT DF_PInfo_Cnt DEFAULT (1),
        LastUseDateConvert BIGINT      NOT NULL CONSTRAINT DF_PInfo_Last DEFAULT (0),
        CONSTRAINT PK_IGC_PartyInfo PRIMARY KEY (Id),
        CONSTRAINT UQ_IGC_PartyInfo_Leader UNIQUE (LeaderName)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_PartyMember', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_PartyMember', N'PartyId') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_PartyMember) DROP TABLE dbo.IGC_PartyMember;');
GO
IF OBJECT_ID(N'dbo.IGC_PartyMember', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_PartyMember
    (
        PartyId          INT         NOT NULL,
        UserName         VARCHAR(10) NOT NULL,
        Channel          INT         NOT NULL CONSTRAINT DF_PMem_Ch DEFAULT (0),
        cLevel           INT         NOT NULL CONSTRAINT DF_PMem_Lvl DEFAULT (1),
        [Class]          INT         NOT NULL CONSTRAINT DF_PMem_Cls DEFAULT (0),
        IsLeader         TINYINT     NOT NULL CONSTRAINT DF_PMem_Lead DEFAULT (0),
        IsEnergyElf      TINYINT     NOT NULL CONSTRAINT DF_PMem_Elf DEFAULT (0),
        IsMuHelperAssist TINYINT     NOT NULL CONSTRAINT DF_PMem_MHA DEFAULT (0),
        IsOnline         TINYINT     NOT NULL CONSTRAINT DF_PMem_On DEFAULT (1),
        LastChangeTime   BIGINT      NOT NULL CONSTRAINT DF_PMem_Time DEFAULT (0),
        CONSTRAINT PK_IGC_PartyMember PRIMARY KEY (PartyId, UserName)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_GuildMatching', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_GuildMatching', N'GuildNum') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_GuildMatching) DROP TABLE dbo.IGC_GuildMatching;');
GO
IF OBJECT_ID(N'dbo.IGC_GuildMatching', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_GuildMatching
    (
        identNo           INT          IDENTITY(1,1) NOT NULL,
        GuildNum          INT          NOT NULL,
        GuildName         VARCHAR(8)   NOT NULL,
        GuildMasterName   VARCHAR(10)  NOT NULL,
        GuildMasterLevel  INT          NOT NULL CONSTRAINT DF_GM_GMLvl DEFAULT (1),
        GuildMemberCnt    INT          NOT NULL CONSTRAINT DF_GM_Cnt DEFAULT (1),
        Memo              VARCHAR(40)  NOT NULL CONSTRAINT DF_GM_Memo DEFAULT (''),
        GensType          TINYINT      NOT NULL CONSTRAINT DF_GM_Gens DEFAULT (0),
        [Description]     VARCHAR(100) NOT NULL CONSTRAINT DF_GM_Desc DEFAULT (''),
        ReqMinLevel       INT          NOT NULL CONSTRAINT DF_GM_MinL DEFAULT (1),
        ReqMaxLevel       INT          NOT NULL CONSTRAINT DF_GM_MaxL DEFAULT (1800),
        GuildAverageLevel INT          NOT NULL CONSTRAINT DF_GM_AvgL DEFAULT (1),
        CONSTRAINT PK_IGC_GuildMatching PRIMARY KEY (GuildNum)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_GuildMatchingWait', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_GuildMatchingWait', N'GuildNum') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_GuildMatchingWait) DROP TABLE dbo.IGC_GuildMatchingWait;');
GO
IF OBJECT_ID(N'dbo.IGC_GuildMatchingWait', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_GuildMatchingWait
    (
        GuildNum       INT         NOT NULL,
        ApplicantName  VARCHAR(10) NOT NULL,
        ApplicantClass INT         NOT NULL CONSTRAINT DF_GMW_Cls DEFAULT (0),
        ApplicantLevel INT         NOT NULL CONSTRAINT DF_GMW_Lvl DEFAULT (1),
        [State]        INT         NOT NULL CONSTRAINT DF_GMW_State DEFAULT (0),
        CONSTRAINT PK_IGC_GuildMatchingWait PRIMARY KEY (ApplicantName)
    );
END
GO

/* ---- Misc Logs, Limits, Drop, BattleCore ---- */
IF OBJECT_ID(N'dbo.IGC_BlockChat', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_BlockChat
    (
        Name        VARCHAR(10) NOT NULL,
        BlockedName VARCHAR(10) NOT NULL,
        CONSTRAINT PK_IGC_BlockChat PRIMARY KEY (Name, BlockedName)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_DuelLog', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_DuelLog
    (
        Id      BIGINT      IDENTITY(1,1) NOT NULL,
        Player1 VARCHAR(10) NOT NULL,
        Player2 VARCHAR(10) NOT NULL,
        Score1  INT         NOT NULL CONSTRAINT DF_DL_S1 DEFAULT (0),
        Score2  INT         NOT NULL CONSTRAINT DF_DL_S2 DEFAULT (0),
        Winner  INT         NOT NULL CONSTRAINT DF_DL_W DEFAULT (0),
        [Date]  DATETIME    NOT NULL CONSTRAINT DF_DL_Date DEFAULT (GETDATE()),
        CONSTRAINT PK_IGC_DuelLog PRIMARY KEY (Id)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_FavouriteWarpData', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_FavouriteWarpData
    (
        Name         VARCHAR(10) NOT NULL,
        WarpIndex_1  INT NOT NULL CONSTRAINT DF_FWD_I1 DEFAULT (-1),
        WarpMapNum_1 INT NOT NULL CONSTRAINT DF_FWD_M1 DEFAULT (-1),
        WarpIndex_2  INT NOT NULL CONSTRAINT DF_FWD_I2 DEFAULT (-1),
        WarpMapNum_2 INT NOT NULL CONSTRAINT DF_FWD_M2 DEFAULT (-1),
        WarpIndex_3  INT NOT NULL CONSTRAINT DF_FWD_I3 DEFAULT (-1),
        WarpMapNum_3 INT NOT NULL CONSTRAINT DF_FWD_M3 DEFAULT (-1),
        WarpIndex_4  INT NOT NULL CONSTRAINT DF_FWD_I4 DEFAULT (-1),
        WarpMapNum_4 INT NOT NULL CONSTRAINT DF_FWD_M4 DEFAULT (-1),
        WarpIndex_5  INT NOT NULL CONSTRAINT DF_FWD_I5 DEFAULT (-1),
        WarpMapNum_5 INT NOT NULL CONSTRAINT DF_FWD_M5 DEFAULT (-1),
        CONSTRAINT PK_IGC_FavouriteWarpData PRIMARY KEY (Name)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_LimitedUseCommand', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_LimitedUseCommand
    (
        memb_guid    INT      NOT NULL,
        character_id INT      NOT NULL,
        cmd_id       INT      NOT NULL,
        usecount     BIGINT   NOT NULL CONSTRAINT DF_LUC_Cnt DEFAULT (0),
        lastuse      DATETIME NOT NULL CONSTRAINT DF_LUC_Last DEFAULT (GETDATE()),
        CONSTRAINT PK_IGC_LimitedUseCommand PRIMARY KEY (memb_guid, character_id, cmd_id)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_MixLostItemInfo', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_MixLostItemInfo
    (
        Id            BIGINT         IDENTITY(1,1) NOT NULL,
        AccountID     VARCHAR(10)    NOT NULL,
        Name          VARCHAR(10)    NOT NULL,
        LostItemCount INT            NOT NULL CONSTRAINT DF_MLII_Cnt DEFAULT (0),
        ItemInfo      VARBINARY(MAX) NULL,
        ItemData      VARBINARY(MAX) NULL,
        LostDate      DATETIME       NOT NULL CONSTRAINT DF_MLII_Date DEFAULT (GETDATE()),
        CONSTRAINT PK_IGC_MixLostItemInfo PRIMARY KEY (Id)
    );
END
ELSE
BEGIN
    IF COL_LENGTH(N'dbo.IGC_MixLostItemInfo', N'LostItemCount') IS NULL
        ALTER TABLE dbo.IGC_MixLostItemInfo ADD LostItemCount INT NOT NULL CONSTRAINT DF_MLII_Cnt DEFAULT (0);
    IF COL_LENGTH(N'dbo.IGC_MixLostItemInfo', N'ItemInfo') IS NULL
        ALTER TABLE dbo.IGC_MixLostItemInfo ADD ItemInfo VARBINARY(MAX) NULL;
END
GO

IF OBJECT_ID(N'dbo.IGC_MossLottery_Log', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_MossLottery_Log
    (
        Id                 BIGINT      IDENTITY(1,1) NOT NULL,
        character_id       INT         NOT NULL,
        section_id         INT         NOT NULL,
        item_type          INT         NOT NULL,
        item_index         INT         NOT NULL,
        item_durability    INT         NOT NULL,
        item_skill         INT         NOT NULL,
        item_luck          INT         NOT NULL,
        item_option        INT         NOT NULL,
        item_exoption      VARCHAR(64) NOT NULL CONSTRAINT DF_MLL_Ex DEFAULT (''),
        item_setoption     INT         NOT NULL,
        item_mainattribute INT         NOT NULL,
        item_socket        VARCHAR(64) NOT NULL CONSTRAINT DF_MLL_Sock DEFAULT (''),
        create_date        DATETIME    NOT NULL CONSTRAINT DF_MLL_Date DEFAULT (GETDATE()),
        CONSTRAINT PK_IGC_MossLottery_Log PRIMARY KEY (Id)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_PkClearCooldown', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_PkClearCooldown
    (
        id    INT    NOT NULL,
        epoch BIGINT NOT NULL CONSTRAINT DF_PKCC_Ep DEFAULT (0),
        CONSTRAINT PK_IGC_PkClearCooldown PRIMARY KEY (id)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_RealmItemDrop', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_RealmItemDrop
    (
        item_drop_id    INT NOT NULL,
        item_drop_count INT NOT NULL CONSTRAINT DF_RID_Cnt DEFAULT (0),
        CONSTRAINT PK_IGC_RealmItemDrop PRIMARY KEY (item_drop_id)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_CharacterItemDrop', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_CharacterItemDrop', N'CharacterID') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_CharacterItemDrop) DROP TABLE dbo.IGC_CharacterItemDrop;');
GO
IF OBJECT_ID(N'dbo.IGC_CharacterItemDrop', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_CharacterItemDrop
    (
        CharacterID     INT NOT NULL,
        item_drop_id    INT NOT NULL,
        item_drop_count INT NOT NULL CONSTRAINT DF_CID_Cnt DEFAULT (0),
        CONSTRAINT PK_IGC_CharacterItemDrop PRIMARY KEY (CharacterID, item_drop_id)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_RestrictedItemInfo', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_RestrictedItemInfo
    (
        AccountID  VARCHAR(10) NOT NULL,
        ItemCode   INT         NOT NULL,
        ItemName   VARCHAR(64) NOT NULL CONSTRAINT DF_RII_Name DEFAULT (''),
        ItemSerial BIGINT      NOT NULL,
        CONSTRAINT PK_IGC_RestrictedItemInfo PRIMARY KEY (AccountID, ItemSerial)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_ValueLimit', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_ValueLimit
    (
        character_id INT    NOT NULL,
        kind         INT    NOT NULL,
        [value]      BIGINT NOT NULL CONSTRAINT DF_VL_Val DEFAULT (0),
        CONSTRAINT PK_IGC_ValueLimit PRIMARY KEY (character_id, kind)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_EvolutionMonsterInfo', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_EvolutionMonsterInfo', N'MonsterIndex1') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_EvolutionMonsterInfo) DROP TABLE dbo.IGC_EvolutionMonsterInfo;');
GO
IF OBJECT_ID(N'dbo.IGC_EvolutionMonsterInfo', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_EvolutionMonsterInfo
    (
        AccountID     VARCHAR(10) NOT NULL,
        Name          VARCHAR(10) NOT NULL,
        MonsterIndex1 INT         NOT NULL CONSTRAINT DF_EMI_MI1 DEFAULT (65535),
        MonsterLevel1 INT         NOT NULL CONSTRAINT DF_EMI_ML1 DEFAULT (0),
        KillCount1    INT         NOT NULL CONSTRAINT DF_EMI_KC1 DEFAULT (0),
        MonsterIndex2 INT         NOT NULL CONSTRAINT DF_EMI_MI2 DEFAULT (65535),
        MonsterLevel2 INT         NOT NULL CONSTRAINT DF_EMI_ML2 DEFAULT (0),
        KillCount2    INT         NOT NULL CONSTRAINT DF_EMI_KC2 DEFAULT (0),
        MonsterIndex3 INT         NOT NULL CONSTRAINT DF_EMI_MI3 DEFAULT (65535),
        MonsterLevel3 INT         NOT NULL CONSTRAINT DF_EMI_ML3 DEFAULT (0),
        KillCount3    INT         NOT NULL CONSTRAINT DF_EMI_KC3 DEFAULT (0),
        MonsterIndex4 INT         NOT NULL CONSTRAINT DF_EMI_MI4 DEFAULT (65535),
        MonsterLevel4 INT         NOT NULL CONSTRAINT DF_EMI_ML4 DEFAULT (0),
        KillCount4    INT         NOT NULL CONSTRAINT DF_EMI_KC4 DEFAULT (0),
        MonsterIndex5 INT         NOT NULL CONSTRAINT DF_EMI_MI5 DEFAULT (65535),
        MonsterLevel5 INT         NOT NULL CONSTRAINT DF_EMI_ML5 DEFAULT (0),
        KillCount5    INT         NOT NULL CONSTRAINT DF_EMI_KC5 DEFAULT (0),
        AccumDmg      BIGINT      NOT NULL CONSTRAINT DF_EMI_Dmg DEFAULT (0),
        CONSTRAINT PK_IGC_EvolutionMonsterInfo PRIMARY KEY (Name)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_PlayTimeEvent', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_PlayTimeEvent', N'CompleteGrade') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_PlayTimeEvent) DROP TABLE dbo.IGC_PlayTimeEvent;');
GO
IF OBJECT_ID(N'dbo.IGC_PlayTimeEvent', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_PlayTimeEvent
    (
        Name          VARCHAR(10) NOT NULL,
        CompleteGrade INT         NOT NULL CONSTRAINT DF_PTE_CG DEFAULT (0),
        ItemRecvGrade INT         NOT NULL CONSTRAINT DF_PTE_IRG DEFAULT (0),
        PlayTime      INT         NOT NULL CONSTRAINT DF_PTE_Sec DEFAULT (0),
        CONSTRAINT PK_IGC_PlayTimeEvent PRIMARY KEY (Name)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_RestoreInventory', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_RestoreInventory
    (
        Name      VARCHAR(10)    NOT NULL,
        Inventory VARBINARY(MAX) NULL,
        CONSTRAINT PK_IGC_RestoreInventory PRIMARY KEY (Name)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_BattleCore_UserMap', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_BattleCore_UserMap
    (
        ServerCode    INT         NOT NULL,
        AccountID     VARCHAR(10) NOT NULL,
        RealName      VARCHAR(10) NOT NULL,
        BCName        VARCHAR(10) NOT NULL CONSTRAINT DF_BCUM_BCName DEFAULT (''),
        RegisterState TINYINT     NOT NULL CONSTRAINT DF_BCUM_State DEFAULT (0),
        RegisterMonth TINYINT     NOT NULL CONSTRAINT DF_BCUM_Month DEFAULT (0),
        RegisterDay   TINYINT     NOT NULL CONSTRAINT DF_BCUM_Day DEFAULT (0),
        RegDate       DATETIME    NOT NULL CONSTRAINT DF_BCUM_Date DEFAULT (GETDATE()),
        CONSTRAINT PK_IGC_BattleCore_UserMap PRIMARY KEY (ServerCode, AccountID, RealName)
    );
END
ELSE
BEGIN
    IF COL_LENGTH(N'dbo.IGC_BattleCore_UserMap', N'RegisterState') IS NULL
        ALTER TABLE dbo.IGC_BattleCore_UserMap ADD RegisterState TINYINT NOT NULL CONSTRAINT DF_BCUM_State DEFAULT (0);
    IF COL_LENGTH(N'dbo.IGC_BattleCore_UserMap', N'RegisterMonth') IS NULL
        ALTER TABLE dbo.IGC_BattleCore_UserMap ADD RegisterMonth TINYINT NOT NULL CONSTRAINT DF_BCUM_Month DEFAULT (0);
    IF COL_LENGTH(N'dbo.IGC_BattleCore_UserMap', N'RegisterDay') IS NULL
        ALTER TABLE dbo.IGC_BattleCore_UserMap ADD RegisterDay TINYINT NOT NULL CONSTRAINT DF_BCUM_Day DEFAULT (0);
    IF COL_LENGTH(N'dbo.IGC_BattleCore_UserMap', N'RegDate') IS NULL
        ALTER TABLE dbo.IGC_BattleCore_UserMap ADD RegDate DATETIME NOT NULL CONSTRAINT DF_BCUM_Date DEFAULT (GETDATE());
END
GO

IF OBJECT_ID(N'dbo.IGC_BattleCore_Reward', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_BattleCore_Reward
    (
        Id              INT         IDENTITY(1,1) NOT NULL,
        ServerKind      INT         NOT NULL CONSTRAINT DF_BCR_Kind DEFAULT (0),
        AccountID       VARCHAR(10) NOT NULL CONSTRAINT DF_BCR_Acc DEFAULT (''),
        Name            VARCHAR(10) NOT NULL,
        ServerCode      INT         NOT NULL CONSTRAINT DF_BCR_Srv DEFAULT (0),
        ContentsType    INT         NOT NULL CONSTRAINT DF_BCR_CT DEFAULT (0),
        SubContentsType INT         NOT NULL CONSTRAINT DF_BCR_SCT DEFAULT (0),
        ItemCode        INT         NOT NULL CONSTRAINT DF_BCR_Item DEFAULT (0),
        ItemCount       INT         NOT NULL CONSTRAINT DF_BCR_Cnt DEFAULT (0),
        TakeState       TINYINT     NOT NULL CONSTRAINT DF_BCR_Take DEFAULT (0),
        CreatedAt       DATETIME    NOT NULL CONSTRAINT DF_BCR_Date DEFAULT (GETDATE()),
        CONSTRAINT PK_IGC_BattleCore_Reward PRIMARY KEY (Id)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_BattleCore_PetInfo', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_BattleCore_PetInfo
    (
        ServerCode INT    NOT NULL,
        ItemSerial BIGINT NOT NULL,
        Pet_Level  INT    NOT NULL CONSTRAINT DF_BCP_Lvl DEFAULT (1),
        Pet_Exp    BIGINT NOT NULL CONSTRAINT DF_BCP_Exp DEFAULT (0),
        CONSTRAINT PK_IGC_BattleCore_PetInfo PRIMARY KEY (ServerCode, ItemSerial)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_BattleCore_JewelOfHarmony', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_BattleCore_JewelOfHarmony
    (
        ServerCode INT    NOT NULL,
        Serial     BIGINT NOT NULL,
        Opt1       INT    NOT NULL CONSTRAINT DF_BCJ_O1 DEFAULT (0),
        Opt1value  INT    NOT NULL CONSTRAINT DF_BCJ_O1V DEFAULT (0),
        Opt2       INT    NOT NULL CONSTRAINT DF_BCJ_O2 DEFAULT (0),
        Opt2value  INT    NOT NULL CONSTRAINT DF_BCJ_O2V DEFAULT (0),
        Opt3       INT    NOT NULL CONSTRAINT DF_BCJ_O3 DEFAULT (0),
        Opt3value  INT    NOT NULL CONSTRAINT DF_BCJ_O3V DEFAULT (0),
        CONSTRAINT PK_IGC_BattleCore_JewelOfHarmony PRIMARY KEY (ServerCode, Serial)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_ManualPlay_PlayTime', N'U') IS NOT NULL AND COL_LENGTH(N'dbo.IGC_ManualPlay_PlayTime', N'Value1') IS NULL
    EXEC(N'IF NOT EXISTS (SELECT 1 FROM dbo.IGC_ManualPlay_PlayTime) DROP TABLE dbo.IGC_ManualPlay_PlayTime;');
GO
IF OBJECT_ID(N'dbo.IGC_ManualPlay_PlayTime', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_ManualPlay_PlayTime
    (
        Name   VARCHAR(10) NOT NULL,
        Value1 BIGINT      NOT NULL CONSTRAINT DF_MPPT_V1 DEFAULT (0),
        Value2 BIGINT      NOT NULL CONSTRAINT DF_MPPT_V2 DEFAULT (0),
        CONSTRAINT PK_IGC_ManualPlay_PlayTime PRIMARY KEY (Name)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_SkinShop', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_SkinShop
    (
        CharId      INT      NOT NULL,
        SkinId      INT      NOT NULL,
        Permanent   BIT      NOT NULL DEFAULT 0,
        ExpireAt    DATETIME2 NULL,
        Active      BIT      NOT NULL DEFAULT 0,
        OptionIndex INT      NOT NULL DEFAULT 0,
        LastPrice   INT      NOT NULL DEFAULT 0,
        LastCoin    TINYINT  NOT NULL DEFAULT 0,
        CONSTRAINT PK_IGC_SkinShop PRIMARY KEY (CharId, SkinId)
    );
END
GO

IF OBJECT_ID(N'dbo.IGC_CoinExchangeHistory', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.IGC_CoinExchangeHistory
    (
        Id         INT       IDENTITY(1,1) NOT NULL,
        CharId     INT       NOT NULL,
        SpentWCoin INT       NOT NULL,
        GainedRuud INT       NOT NULL,
        CreatedAt  DATETIME2 NOT NULL DEFAULT GETDATE(),
        CONSTRAINT PK_IGC_CoinExchangeHistory PRIMARY KEY (Id)
    );
END
GO
