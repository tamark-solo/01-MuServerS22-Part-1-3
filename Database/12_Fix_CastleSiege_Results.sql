-- 12_Fix_CastleSiege_Results.sql
-- Castle Siege: the procedures answered 0 for every request. GameServer and client read 0 as "failed" and 1 as "done"
-- (GS_DGAnsCastleNpcBuy, GS_DGAnsTaxRateChange, GCAnsRegCastleSiege ...): a guild was told that its registration or its marks
-- failed, the lord of the castle could not buy, repair or upgrade gates and statues, change the taxes or draw money.
-- Safe to run again; changes no data. The same text is in 04_CharacterDB_Procs_Core.sql for new installations.
--   sqlcmd -S <server> -E -d <MuOnline database> -i 12_Fix_CastleSiege_Results.sql
SET NOCOUNT ON;
SET ANSI_NULLS ON;
SET QUOTED_IDENTIFIER ON;
GO
IF OBJECT_ID(N'dbo.WZ_CS_ModifyCastleOwnerInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_ModifyCastleOwnerInfo];
GO
CREATE PROCEDURE dbo.WZ_CS_ModifyCastleOwnerInfo
    @MapSvrGroup INT,
    @Occupy      INT,
    @OwnerGuild  VARCHAR(8)
AS
BEGIN
    SET NOCOUNT ON;
    UPDATE dbo.MuCastle_DATA SET CASTLE_OCCUPY = @Occupy, OWNER_GUILD = @OwnerGuild WHERE MAP_SVR_GROUP = @MapSvrGroup;
    SELECT CAST(1 AS INT) AS QueryResult;
END
GO

IF OBJECT_ID(N'dbo.WZ_CS_ModifyCastleSchedule', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_ModifyCastleSchedule];
GO
CREATE PROCEDURE dbo.WZ_CS_ModifyCastleSchedule
    @MapSvrGroup INT,
    @SYear INT, @SMonth INT, @SDay INT,
    @EYear INT, @EMonth INT, @EDay INT
AS
BEGIN
    SET NOCOUNT ON;
    UPDATE dbo.MuCastle_DATA
    SET SIEGE_START_DATE = DATEFROMPARTS(@SYear, @SMonth, @SDay),
        SIEGE_END_DATE   = DATEFROMPARTS(@EYear, @EMonth, @EDay)
    WHERE MAP_SVR_GROUP = @MapSvrGroup;
    SELECT CAST(1 AS INT) AS QueryResult;
END
GO

IF OBJECT_ID(N'dbo.WZ_CS_ModifyGuildGiveUp', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_ModifyGuildGiveUp];
GO
CREATE PROCEDURE dbo.WZ_CS_ModifyGuildGiveUp
    @MapSvrGroup INT,
    @GuildName   VARCHAR(8),
    @GiveUp      INT
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @Del INT = 0;
    SELECT @Del = ISNULL(REG_MARKS, 0) FROM dbo.MuCastle_REG_SIEGE WHERE MAP_SVR_GROUP = @MapSvrGroup AND REG_SIEGE_GUILD = @GuildName;
    UPDATE dbo.MuCastle_REG_SIEGE SET IS_GIVEUP = @GiveUp WHERE MAP_SVR_GROUP = @MapSvrGroup AND REG_SIEGE_GUILD = @GuildName;
    /* Note exact DataServer column typo: QeuryResult */
    SELECT @Del AS DEL_MARKS, CAST(1 AS INT) AS QeuryResult;
END
GO

IF OBJECT_ID(N'dbo.WZ_CS_ModifyGuildMarkReset', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_ModifyGuildMarkReset];
GO
CREATE PROCEDURE dbo.WZ_CS_ModifyGuildMarkReset
    @MapSvrGroup INT,
    @GuildName   VARCHAR(8)
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @Del INT = 0;
    SELECT @Del = ISNULL(REG_MARKS, 0) FROM dbo.MuCastle_REG_SIEGE WHERE MAP_SVR_GROUP = @MapSvrGroup AND REG_SIEGE_GUILD = @GuildName;
    UPDATE dbo.MuCastle_REG_SIEGE SET REG_MARKS = 0 WHERE MAP_SVR_GROUP = @MapSvrGroup AND REG_SIEGE_GUILD = @GuildName;
    SELECT @Del AS DEL_MARKS, CAST(1 AS INT) AS QueryResult;
END
GO

IF OBJECT_ID(N'dbo.WZ_CS_ModifyMoney', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_ModifyMoney];
GO
CREATE PROCEDURE dbo.WZ_CS_ModifyMoney
    @MapSvrGroup INT,
    @MoneyDelta  INT
AS
BEGIN
    SET NOCOUNT ON;
    -- 0: the castle does not have that much
    IF EXISTS (SELECT 1 FROM dbo.MuCastle_DATA WHERE MAP_SVR_GROUP = @MapSvrGroup AND MONEY + @MoneyDelta < 0)
    BEGIN
        SELECT CAST(MONEY AS BIGINT) AS MONEY, CAST(0 AS INT) AS QueryResult FROM dbo.MuCastle_DATA WHERE MAP_SVR_GROUP = @MapSvrGroup;
        RETURN;
    END
    UPDATE dbo.MuCastle_DATA SET MONEY = MONEY + @MoneyDelta WHERE MAP_SVR_GROUP = @MapSvrGroup;
    SELECT CAST(MONEY AS BIGINT) AS MONEY, CAST(1 AS INT) AS QueryResult FROM dbo.MuCastle_DATA WHERE MAP_SVR_GROUP = @MapSvrGroup;
END
GO

IF OBJECT_ID(N'dbo.WZ_CS_ModifySiegeEnd', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_ModifySiegeEnd];
GO
CREATE PROCEDURE dbo.WZ_CS_ModifySiegeEnd
    @MapSvrGroup INT,
    @Ended       INT
AS
BEGIN
    SET NOCOUNT ON;
    UPDATE dbo.MuCastle_DATA SET SIEGE_ENDED = @Ended WHERE MAP_SVR_GROUP = @MapSvrGroup;
    SELECT CAST(1 AS INT) AS QueryResult;
END
GO

IF OBJECT_ID(N'dbo.WZ_CS_ModifyTaxRate', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_ModifyTaxRate];
GO
CREATE PROCEDURE dbo.WZ_CS_ModifyTaxRate
    @MapSvrGroup INT,
    @TaxKind     INT,
    @TaxRate     INT
AS
BEGIN
    SET NOCOUNT ON;
    IF @TaxKind = 1 UPDATE dbo.MuCastle_DATA SET TAX_RATE_CHAOS = @TaxRate WHERE MAP_SVR_GROUP = @MapSvrGroup;
    ELSE IF @TaxKind = 2 UPDATE dbo.MuCastle_DATA SET TAX_RATE_STORE = @TaxRate WHERE MAP_SVR_GROUP = @MapSvrGroup;
    ELSE IF @TaxKind = 3 UPDATE dbo.MuCastle_DATA SET TAX_HUNT_ZONE = @TaxRate WHERE MAP_SVR_GROUP = @MapSvrGroup;
    SELECT @TaxKind AS TaxKind, @TaxRate AS TaxRate, CAST(1 AS INT) AS QueryResult;
END
GO

IF OBJECT_ID(N'dbo.WZ_CS_ReqNpcBuy', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_ReqNpcBuy];
GO
CREATE PROCEDURE dbo.WZ_CS_ReqNpcBuy
    @MapSvrGroup INT, @NpcNumber INT, @NpcIndex INT, @DfLevel INT, @RgLevel INT, @MaxHp INT, @Hp INT, @X INT, @Y INT, @Dir INT
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.MuCastle_NPC WHERE MAP_SVR_GROUP = @MapSvrGroup AND NPC_NUMBER = @NpcNumber AND NPC_INDEX = @NpcIndex)
        UPDATE dbo.MuCastle_NPC SET NPC_DF_LEVEL = @DfLevel, NPC_RG_LEVEL = @RgLevel, NPC_MAXHP = @MaxHp, NPC_HP = @Hp, NPC_X = @X, NPC_Y = @Y, NPC_DIR = @Dir
        WHERE MAP_SVR_GROUP = @MapSvrGroup AND NPC_NUMBER = @NpcNumber AND NPC_INDEX = @NpcIndex;
    ELSE
        INSERT INTO dbo.MuCastle_NPC (MAP_SVR_GROUP, NPC_NUMBER, NPC_INDEX, NPC_DF_LEVEL, NPC_RG_LEVEL, NPC_MAXHP, NPC_HP, NPC_X, NPC_Y, NPC_DIR)
        VALUES (@MapSvrGroup, @NpcNumber, @NpcIndex, @DfLevel, @RgLevel, @MaxHp, @Hp, @X, @Y, @Dir);
    SELECT CAST(1 AS INT) AS QueryResult;
END
GO

IF OBJECT_ID(N'dbo.WZ_CS_ReqNpcRemove', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_ReqNpcRemove];
GO
CREATE PROCEDURE dbo.WZ_CS_ReqNpcRemove
    @MapSvrGroup INT, @NpcNumber INT, @NpcIndex INT
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.MuCastle_NPC WHERE MAP_SVR_GROUP = @MapSvrGroup AND NPC_NUMBER = @NpcNumber AND NPC_INDEX = @NpcIndex;
    SELECT CAST(1 AS INT) AS QueryResult;
END
GO

IF OBJECT_ID(N'dbo.WZ_CS_ReqNpcRepair', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_ReqNpcRepair];
GO
CREATE PROCEDURE dbo.WZ_CS_ReqNpcRepair
    @MapSvrGroup INT, @NpcNumber INT, @NpcIndex INT
AS
BEGIN
    SET NOCOUNT ON;
    UPDATE dbo.MuCastle_NPC SET NPC_HP = NPC_MAXHP WHERE MAP_SVR_GROUP = @MapSvrGroup AND NPC_NUMBER = @NpcNumber AND NPC_INDEX = @NpcIndex;
    SELECT NPC_HP, NPC_MAXHP, CAST(1 AS INT) AS QueryResult FROM dbo.MuCastle_NPC WHERE MAP_SVR_GROUP = @MapSvrGroup AND NPC_NUMBER = @NpcNumber AND NPC_INDEX = @NpcIndex;
END
GO

IF OBJECT_ID(N'dbo.WZ_CS_ReqNpcUpgrade', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_ReqNpcUpgrade];
GO
CREATE PROCEDURE dbo.WZ_CS_ReqNpcUpgrade
    @MapSvrGroup INT, @NpcNumber INT, @NpcIndex INT, @UpType INT, @UpValue INT
AS
BEGIN
    SET NOCOUNT ON;
    IF @UpType = 1 UPDATE dbo.MuCastle_NPC SET NPC_DF_LEVEL = @UpValue WHERE MAP_SVR_GROUP = @MapSvrGroup AND NPC_NUMBER = @NpcNumber AND NPC_INDEX = @NpcIndex;
    ELSE IF @UpType = 2 UPDATE dbo.MuCastle_NPC SET NPC_RG_LEVEL = @UpValue WHERE MAP_SVR_GROUP = @MapSvrGroup AND NPC_NUMBER = @NpcNumber AND NPC_INDEX = @NpcIndex;
    ELSE IF @UpType = 3 UPDATE dbo.MuCastle_NPC SET NPC_MAXHP = @UpValue, NPC_HP = @UpValue WHERE MAP_SVR_GROUP = @MapSvrGroup AND NPC_NUMBER = @NpcNumber AND NPC_INDEX = @NpcIndex;
    SELECT CAST(1 AS INT) AS QueryResult;
END
GO

IF OBJECT_ID(N'dbo.WZ_CS_ReqRegAttackGuild', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_ReqRegAttackGuild];
GO
CREATE PROCEDURE dbo.WZ_CS_ReqRegAttackGuild
    @MapSvrGroup INT, @GuildName VARCHAR(8)
AS
BEGIN
    SET NOCOUNT ON;
    -- 1 registered, 2 it was already there (the codes of GCAnsRegCastleSiege)
    IF EXISTS (SELECT 1 FROM dbo.MuCastle_REG_SIEGE WHERE MAP_SVR_GROUP = @MapSvrGroup AND REG_SIEGE_GUILD = @GuildName)
    BEGIN
        SELECT CAST(2 AS INT) AS QueryResult;
        RETURN;
    END
    INSERT INTO dbo.MuCastle_REG_SIEGE (MAP_SVR_GROUP, REG_SIEGE_GUILD, REG_MARKS, IS_GIVEUP) VALUES (@MapSvrGroup, @GuildName, 0, 0);
    SELECT CAST(1 AS INT) AS QueryResult;
END
GO

IF OBJECT_ID(N'dbo.WZ_CS_ReqRegGuildMark', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_ReqRegGuildMark];
GO
CREATE PROCEDURE dbo.WZ_CS_ReqRegGuildMark
    @MapSvrGroup INT, @GuildName VARCHAR(8)
AS
BEGIN
    SET NOCOUNT ON;
    IF NOT EXISTS (SELECT 1 FROM dbo.MuCastle_REG_SIEGE WHERE MAP_SVR_GROUP = @MapSvrGroup AND REG_SIEGE_GUILD = @GuildName)
        INSERT INTO dbo.MuCastle_REG_SIEGE (MAP_SVR_GROUP, REG_SIEGE_GUILD, REG_MARKS, IS_GIVEUP) VALUES (@MapSvrGroup, @GuildName, 1, 0);
    ELSE
        UPDATE dbo.MuCastle_REG_SIEGE SET REG_MARKS = REG_MARKS + 1 WHERE MAP_SVR_GROUP = @MapSvrGroup AND REG_SIEGE_GUILD = @GuildName;
    SELECT REG_MARKS, CAST(1 AS INT) AS QueryResult FROM dbo.MuCastle_REG_SIEGE WHERE MAP_SVR_GROUP = @MapSvrGroup AND REG_SIEGE_GUILD = @GuildName;
END
GO

IF OBJECT_ID(N'dbo.WZ_CS_ResetCastleSiege', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_ResetCastleSiege];
GO
CREATE PROCEDURE dbo.WZ_CS_ResetCastleSiege
    @MapSvrGroup INT
AS
BEGIN
    SET NOCOUNT ON;
    UPDATE dbo.MuCastle_DATA SET SIEGE_GUILDLIST_SETTED = 0, SIEGE_ENDED = 0 WHERE MAP_SVR_GROUP = @MapSvrGroup;
    SELECT CAST(1 AS INT) AS QueryResult;
END
GO

IF OBJECT_ID(N'dbo.WZ_CS_ResetCastleTaxInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_ResetCastleTaxInfo];
GO
CREATE PROCEDURE dbo.WZ_CS_ResetCastleTaxInfo
    @MapSvrGroup INT
AS
BEGIN
    SET NOCOUNT ON;
    UPDATE dbo.MuCastle_DATA SET MONEY = 0, TAX_RATE_CHAOS = 0, TAX_RATE_STORE = 0, TAX_HUNT_ZONE = 0 WHERE MAP_SVR_GROUP = @MapSvrGroup;
    SELECT CAST(1 AS INT) AS QueryResult;
END
GO

IF OBJECT_ID(N'dbo.WZ_CS_ResetRegSiegeInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_ResetRegSiegeInfo];
GO
CREATE PROCEDURE dbo.WZ_CS_ResetRegSiegeInfo
    @MapSvrGroup INT
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.MuCastle_REG_SIEGE WHERE MAP_SVR_GROUP = @MapSvrGroup;
    SELECT CAST(1 AS INT) AS QueryResult;
END
GO

IF OBJECT_ID(N'dbo.WZ_CS_ResetSiegeGuildInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_ResetSiegeGuildInfo];
GO
CREATE PROCEDURE dbo.WZ_CS_ResetSiegeGuildInfo
    @MapSvrGroup INT
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.MuCastle_SIEGE_GUILDLIST WHERE MAP_SVR_GROUP = @MapSvrGroup;
    SELECT CAST(1 AS INT) AS QueryResult;
END
GO
PRINT 'Castle Siege: 17 procedures';
GO

-- FIRST_CREATE was always 0: the gates and the Guardian Statues were never written to MuCastle_NPC, so every siege had an open castle
IF OBJECT_ID(N'dbo.WZ_CS_GetCastleTotalInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.WZ_CS_GetCastleTotalInfo;
GO
CREATE PROCEDURE dbo.WZ_CS_GetCastleTotalInfo
    @MapSvrGroup INT,
    @SiegeCycle  INT
AS
BEGIN
    SET NOCOUNT ON;
    IF NOT EXISTS (SELECT 1 FROM dbo.MuCastle_DATA WHERE MAP_SVR_GROUP = @MapSvrGroup)
    BEGIN
        INSERT INTO dbo.MuCastle_DATA (MAP_SVR_GROUP) VALUES (@MapSvrGroup);
    END
    SELECT
        YEAR(SIEGE_START_DATE) AS SYEAR, MONTH(SIEGE_START_DATE) AS SMONTH, DAY(SIEGE_START_DATE) AS SDAY,
        YEAR(SIEGE_END_DATE) AS EYEAR, MONTH(SIEGE_END_DATE) AS EMONTH, DAY(SIEGE_END_DATE) AS EDAY,
        CAST(SIEGE_GUILDLIST_SETTED AS INT) AS SIEGE_GUILDLIST_SETTED,
        CAST(SIEGE_ENDED AS INT) AS SIEGE_ENDED,
        CAST(CASTLE_OCCUPY AS INT) AS CASTLE_OCCUPY,
        CAST(MONEY AS BIGINT) AS MONEY,
        TAX_RATE_CHAOS, TAX_RATE_STORE, TAX_HUNT_ZONE,
        -- 1: the GameServer writes the gates and Guardian Statues of CastleSiege.xml; only for a castle that never had any
        CAST(CASE WHEN CASTLE_OCCUPY = 0 AND NOT EXISTS (SELECT 1 FROM dbo.MuCastle_NPC WHERE MAP_SVR_GROUP = @MapSvrGroup) THEN 1 ELSE 0 END AS INT) AS FIRST_CREATE,
        OWNER_GUILD
    FROM dbo.MuCastle_DATA
    WHERE MAP_SVR_GROUP = @MapSvrGroup;
END
GO
