/* ============================================================================
   MU Online Season 22 Part 1-1 (IGC Server Suite)
   04_CharacterDB_Procs_Core.sql - Stored Procedures Core (CharacterDB)
   Aplicar em: [MuOnline] e [BattleCore]
   Total de procedures neste arquivo: 152
   Target: SQL Server 2012+ (idempotente)
   ============================================================================ */

SET NOCOUNT ON;
GO

IF OBJECT_ID(N'dbo.IGC_AddPartyMember', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_AddPartyMember];
GO
CREATE PROCEDURE dbo.[IGC_AddPartyMember]
    @LeaderName     VARCHAR(128) = NULL,
    @MemberName     VARCHAR(128) = NULL,
    @Channel        INT = 0,
    @Level          INT = 1,
    @Class          INT = 0,
    @EnergyElf      INT = 0,
    @MuHelperAssist INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @PartyId INT = NULL;
    SELECT @PartyId = Id FROM dbo.IGC_PartyInfo WHERE LeaderName = @LeaderName;
    IF @PartyId IS NULL
    BEGIN
        SELECT CAST(-1 AS INT) AS Result;
        RETURN;
    END

    IF EXISTS (SELECT 1 FROM dbo.IGC_PartyMember WHERE PartyId = @PartyId AND UserName = @MemberName)
        UPDATE dbo.IGC_PartyMember
        SET Channel = ISNULL(@Channel, 0), cLevel = ISNULL(@Level, 1), [Class] = ISNULL(@Class, 0),
            IsEnergyElf = ISNULL(@EnergyElf, 0), IsMuHelperAssist = ISNULL(@MuHelperAssist, 0), IsOnline = 1
        WHERE PartyId = @PartyId AND UserName = @MemberName;
    ELSE
        INSERT INTO dbo.IGC_PartyMember (PartyId, UserName, Channel, cLevel, [Class], IsLeader, IsEnergyElf, IsMuHelperAssist, IsOnline, LastChangeTime)
        VALUES (@PartyId, @MemberName, ISNULL(@Channel, 0), ISNULL(@Level, 1), ISNULL(@Class, 0), 0, ISNULL(@EnergyElf, 0), ISNULL(@MuHelperAssist, 0), 1, DATEDIFF(SECOND, '1970-01-01', GETUTCDATE()));

    UPDATE dbo.IGC_PartyInfo
    SET UserCount = (SELECT COUNT(1) FROM dbo.IGC_PartyMember WHERE PartyId = @PartyId)
    WHERE Id = @PartyId;

    SELECT CAST(0 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_BattleCore_AccountUserAdd', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_BattleCore_AccountUserAdd];
GO
CREATE PROCEDURE dbo.[IGC_BattleCore_AccountUserAdd]
    @AccountID     VARCHAR(128) = NULL,
    @Name          VARCHAR(128) = NULL,
    @ServerCode    INT = 0,
    @RegisterState INT = 0,
    @RegisterMonth INT = 0,
    @RegisterDay   INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_BattleCore_UserMap WHERE ServerCode = @ServerCode AND AccountID = @AccountID AND RealName = @Name)
        UPDATE dbo.IGC_BattleCore_UserMap
        SET RegisterState = ISNULL(@RegisterState, 0),
            RegisterMonth = ISNULL(@RegisterMonth, 0),
            RegisterDay   = ISNULL(@RegisterDay, 0),
            RegDate       = GETDATE()
        WHERE ServerCode = @ServerCode AND AccountID = @AccountID AND RealName = @Name;
    ELSE
        INSERT INTO dbo.IGC_BattleCore_UserMap (ServerCode, AccountID, RealName, BCName, RegisterState, RegisterMonth, RegisterDay, RegDate)
        VALUES (@ServerCode, LEFT(ISNULL(@AccountID, ''), 10), LEFT(ISNULL(@Name, ''), 10), LEFT(ISNULL(@Name, ''), 10), ISNULL(@RegisterState, 0), ISNULL(@RegisterMonth, 0), ISNULL(@RegisterDay, 0), GETDATE());
    SELECT CAST(1 AS INT) AS Result, CAST(0 AS INT) AS Left_Second;
END
GO

IF OBJECT_ID(N'dbo.IGC_BattleCore_AccountUserDataCopy', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_BattleCore_AccountUserDataCopy];
GO
CREATE PROCEDURE dbo.[IGC_BattleCore_AccountUserDataCopy]
    @AccountID  VARCHAR(128) = NULL,
    @Name       VARCHAR(128) = NULL,
    @ServerCode INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_BattleCore_UserMap WHERE ServerCode = @ServerCode AND AccountID = @AccountID AND RealName = @Name)
    BEGIN
        UPDATE dbo.IGC_BattleCore_UserMap SET RegDate = GETDATE()
        WHERE ServerCode = @ServerCode AND AccountID = @AccountID AND RealName = @Name;
        SELECT CAST(1 AS INT) AS Result;
    END
    ELSE
        SELECT CAST(0 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_BattleCore_AccountUserDataCopy_Promotion', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_BattleCore_AccountUserDataCopy_Promotion];
GO
CREATE PROCEDURE dbo.[IGC_BattleCore_AccountUserDataCopy_Promotion]
    @AccountID  VARCHAR(128) = NULL,
    @Name       VARCHAR(128) = NULL,
    @ServerCode INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_BattleCore_UserMap WHERE ServerCode = @ServerCode AND AccountID = @AccountID AND RealName = @Name)
    BEGIN
        UPDATE dbo.IGC_BattleCore_UserMap SET RegDate = GETDATE()
        WHERE ServerCode = @ServerCode AND AccountID = @AccountID AND RealName = @Name;
        SELECT CAST(1 AS INT) AS Result;
    END
    ELSE
        SELECT CAST(0 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_BattleCore_AccountUserInfoSelect', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_BattleCore_AccountUserInfoSelect];
GO
CREATE PROCEDURE dbo.[IGC_BattleCore_AccountUserInfoSelect]
    @AccountID         VARCHAR(128) = NULL,
    @Name              VARCHAR(128) = NULL,
    @ServerCode        INT = 0,
    @IsUnityBattleCore INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT RegisterState, RegisterMonth, RegisterDay
    FROM dbo.IGC_BattleCore_UserMap
    WHERE AccountID = @AccountID AND (RealName = @Name OR BCName = @Name)
      AND (ISNULL(@IsUnityBattleCore, 0) = 1 OR ServerCode = @ServerCode);
END
GO

IF OBJECT_ID(N'dbo.IGC_BattleCore_All_GetAndUpdate_RewardInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_BattleCore_All_GetAndUpdate_RewardInfo];
GO
CREATE PROCEDURE dbo.[IGC_BattleCore_All_GetAndUpdate_RewardInfo]
    @BattleKind   INT = 0,
    @Name         VARCHAR(128) = NULL,
    @ServerCode   INT = 0,
    @ContentsType INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @HasReward INT = CASE WHEN EXISTS (
        SELECT 1 FROM dbo.IGC_BattleCore_Reward
        WHERE Name = @Name AND ServerCode = @ServerCode AND TakeState = 0
          AND (ISNULL(@ContentsType, 0) = 0 OR ContentsType = @ContentsType)
    ) THEN 1 ELSE 0 END;

    SELECT
        @HasReward AS [Result],
        ISNULL(@ContentsType, 0) AS [ContentsType],
        ISNULL((SELECT SUM(ItemCount) FROM dbo.IGC_BattleCore_Reward WHERE Name = @Name AND ServerCode = @ServerCode AND TakeState = 0 AND ContentsType = 1 AND SubContentsType = 1), 0) AS [CCF_Reward_PreLeague],
        ISNULL((SELECT SUM(ItemCount) FROM dbo.IGC_BattleCore_Reward WHERE Name = @Name AND ServerCode = @ServerCode AND TakeState = 0 AND ContentsType = 1 AND SubContentsType = 2), 0) AS [CCF_Reward_SemiLeague],
        ISNULL((SELECT SUM(ItemCount) FROM dbo.IGC_BattleCore_Reward WHERE Name = @Name AND ServerCode = @ServerCode AND TakeState = 0 AND ContentsType = 1 AND SubContentsType = 3), 0) AS [CCF_Reward_FinalLeague],
        ISNULL((SELECT SUM(ItemCount) FROM dbo.IGC_BattleCore_Reward WHERE Name = @Name AND ServerCode = @ServerCode AND TakeState = 0 AND ContentsType = 1 AND SubContentsType = 4), 0) AS [CCF_Reward_LastWinner],
        ISNULL((SELECT SUM(ItemCount) FROM dbo.IGC_BattleCore_Reward WHERE Name = @Name AND ServerCode = @ServerCode AND TakeState = 0 AND ContentsType = 2 AND SubContentsType = 1), 0) AS [DSF_Reward_PreLeague],
        ISNULL((SELECT SUM(ItemCount) FROM dbo.IGC_BattleCore_Reward WHERE Name = @Name AND ServerCode = @ServerCode AND TakeState = 0 AND ContentsType = 2 AND SubContentsType = 2), 0) AS [DSF_Reward_SemiLeague],
        ISNULL((SELECT SUM(ItemCount) FROM dbo.IGC_BattleCore_Reward WHERE Name = @Name AND ServerCode = @ServerCode AND TakeState = 0 AND ContentsType = 2 AND SubContentsType = 3), 0) AS [DSF_Reward_FinalLeague],
        ISNULL((SELECT SUM(ItemCount) FROM dbo.IGC_BattleCore_Reward WHERE Name = @Name AND ServerCode = @ServerCode AND TakeState = 0 AND ContentsType = 2 AND SubContentsType = 4), 0) AS [DSF_Reward_LastWinner],
        ISNULL((SELECT SUM(ItemCount) FROM dbo.IGC_BattleCore_Reward WHERE Name = @Name AND ServerCode = @ServerCode AND TakeState = 0 AND ContentsType = 3 AND SubContentsType = 1), 0) AS [CC_Reward_General],
        ISNULL((SELECT SUM(ItemCount) FROM dbo.IGC_BattleCore_Reward WHERE Name = @Name AND ServerCode = @ServerCode AND TakeState = 0 AND ContentsType = 3 AND SubContentsType = 2), 0) AS [CC_Reward_LastWinner],
        ISNULL((SELECT SUM(ItemCount) FROM dbo.IGC_BattleCore_Reward WHERE Name = @Name AND ServerCode = @ServerCode AND TakeState = 0 AND ContentsType = 4 AND SubContentsType = 1), 0) AS [DSN_Reward_Type_1],
        ISNULL((SELECT SUM(ItemCount) FROM dbo.IGC_BattleCore_Reward WHERE Name = @Name AND ServerCode = @ServerCode AND TakeState = 0 AND ContentsType = 4 AND SubContentsType = 2), 0) AS [DSN_Reward_Type_2],
        ISNULL((SELECT SUM(ItemCount) FROM dbo.IGC_BattleCore_Reward WHERE Name = @Name AND ServerCode = @ServerCode AND TakeState = 0 AND ContentsType = 4 AND SubContentsType = 3), 0) AS [DSN_Reward_Type_3],
        ISNULL((SELECT SUM(ItemCount) FROM dbo.IGC_BattleCore_Reward WHERE Name = @Name AND ServerCode = @ServerCode AND TakeState = 0 AND ContentsType = 4 AND SubContentsType = 4), 0) AS [DSN_Reward_Type_4],
        ISNULL((SELECT SUM(ItemCount) FROM dbo.IGC_BattleCore_Reward WHERE Name = @Name AND ServerCode = @ServerCode AND TakeState = 0 AND ContentsType = 4 AND SubContentsType = 5), 0) AS [DSN_Reward_Type_5],
        ISNULL((SELECT SUM(ItemCount) FROM dbo.IGC_BattleCore_Reward WHERE Name = @Name AND ServerCode = @ServerCode AND TakeState = 0 AND ContentsType = 4 AND SubContentsType = 6), 0) AS [DSN_Reward_Type_6],
        ISNULL((SELECT SUM(ItemCount) FROM dbo.IGC_BattleCore_Reward WHERE Name = @Name AND ServerCode = @ServerCode AND TakeState = 0 AND ContentsType = 4 AND SubContentsType = 7), 0) AS [DSN_Reward_Type_7],
        ISNULL((SELECT SUM(ItemCount) FROM dbo.IGC_BattleCore_Reward WHERE Name = @Name AND ServerCode = @ServerCode AND TakeState = 0 AND ContentsType = 4 AND SubContentsType = 8), 0) AS [DSN_Reward_Type_8],
        ISNULL((SELECT SUM(ItemCount) FROM dbo.IGC_BattleCore_Reward WHERE Name = @Name AND ServerCode = @ServerCode AND TakeState = 0 AND ContentsType = 4 AND SubContentsType = 9), 0) AS [DSN_Reward_Type_9],
        ISNULL((SELECT SUM(ItemCount) FROM dbo.IGC_BattleCore_Reward WHERE Name = @Name AND ServerCode = @ServerCode AND TakeState = 0 AND ContentsType = 4 AND SubContentsType = 10), 0) AS [DSN_Reward_Type_10],
        ISNULL((SELECT SUM(ItemCount) FROM dbo.IGC_BattleCore_Reward WHERE Name = @Name AND ServerCode = @ServerCode AND TakeState = 0 AND ContentsType = 4 AND SubContentsType = 11), 0) AS [DSN_Reward_Type_11],
        ISNULL((SELECT SUM(ItemCount) FROM dbo.IGC_BattleCore_Reward WHERE Name = @Name AND ServerCode = @ServerCode AND TakeState = 0 AND ContentsType = 4 AND SubContentsType = 12), 0) AS [DSN_Reward_Type_12],
        ISNULL((SELECT SUM(ItemCount) FROM dbo.IGC_BattleCore_Reward WHERE Name = @Name AND ServerCode = @ServerCode AND TakeState = 0 AND ContentsType = 4 AND SubContentsType = 13), 0) AS [DSN_Reward_Type_13],
        ISNULL((SELECT SUM(ItemCount) FROM dbo.IGC_BattleCore_Reward WHERE Name = @Name AND ServerCode = @ServerCode AND TakeState = 0 AND ContentsType = 4 AND SubContentsType = 14), 0) AS [DSN_Reward_Type_14];

    IF @HasReward = 1
        UPDATE dbo.IGC_BattleCore_Reward
        SET TakeState = 1
        WHERE Name = @Name AND ServerCode = @ServerCode AND TakeState = 0
          AND (ISNULL(@ContentsType, 0) = 0 OR ContentsType = @ContentsType);
END
GO

IF OBJECT_ID(N'dbo.IGC_BattleCore_CancelToJoin', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_BattleCore_CancelToJoin];
GO
CREATE PROCEDURE dbo.[IGC_BattleCore_CancelToJoin]
    @AccountID  VARCHAR(128) = NULL,
    @Name       VARCHAR(128) = NULL,
    @ServerCode INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_BattleCore_UserMap
    WHERE ServerCode = @ServerCode AND AccountID = @AccountID AND RealName = @Name;
    SELECT CAST(1 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_BattleCore_DeleteCharacter', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_BattleCore_DeleteCharacter];
GO
CREATE PROCEDURE dbo.[IGC_BattleCore_DeleteCharacter]
    @AccountID  VARCHAR(128) = NULL,
    @Name       VARCHAR(128) = NULL,
    @ServerCode INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_BattleCore_UserMap
    WHERE ServerCode = @ServerCode AND AccountID = @AccountID AND RealName = @Name;
    DELETE FROM dbo.IGC_BattleCore_Reward
    WHERE ServerCode = @ServerCode AND AccountID = @AccountID AND Name = @Name;
    SELECT CAST(1 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_BattleCore_GetRealName', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_BattleCore_GetRealName];
GO
CREATE PROCEDURE dbo.[IGC_BattleCore_GetRealName]
    @p1 VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    SELECT CAST('' AS VARCHAR(64)) AS [Name], CAST(0 AS INT) AS [ServerCode];
END
GO

IF OBJECT_ID(N'dbo.IGC_BattleCore_JewelOfHarmonyCopy', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_BattleCore_JewelOfHarmonyCopy];
GO
CREATE PROCEDURE dbo.[IGC_BattleCore_JewelOfHarmonyCopy]
    @Serial     BIGINT = 0,
    @ServerCode INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_HarmonyItemData WHERE Serial = @Serial)
    BEGIN
        DECLARE @O1 INT=0, @O1V INT=0, @O2 INT=0, @O2V INT=0, @O3 INT=0, @O3V INT=0;
        SELECT @O1=Opt1, @O1V=Opt1value, @O2=Opt2, @O2V=Opt2value, @O3=Opt3, @O3V=Opt3value
        FROM dbo.IGC_HarmonyItemData WHERE Serial = @Serial;
        EXEC dbo.IGC_BattleCore_JewelOfHarmonySave @O1, @O1V, @O2, @O2V, @O3, @O3V, @Serial, @ServerCode;
    END
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_BattleCore_JewelOfHarmonyDelete', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_BattleCore_JewelOfHarmonyDelete];
GO
CREATE PROCEDURE dbo.[IGC_BattleCore_JewelOfHarmonyDelete]
    @Serial     BIGINT = 0,
    @ServerCode INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_BattleCore_JewelOfHarmony WHERE ServerCode = @ServerCode AND Serial = @Serial;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_BattleCore_JewelOfHarmonyLoad', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_BattleCore_JewelOfHarmonyLoad];
GO
CREATE PROCEDURE dbo.[IGC_BattleCore_JewelOfHarmonyLoad]
    @Serial     BIGINT = 0,
    @ServerCode INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT Opt1, Opt1value, Opt2, Opt2value, Opt3, Opt3value
    FROM dbo.IGC_BattleCore_JewelOfHarmony
    WHERE ServerCode = @ServerCode AND Serial = @Serial;
END
GO

IF OBJECT_ID(N'dbo.IGC_BattleCore_JewelOfHarmonySave', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_BattleCore_JewelOfHarmonySave];
GO
CREATE PROCEDURE dbo.[IGC_BattleCore_JewelOfHarmonySave]
    @Opt1       INT = 0, @Opt1Value INT = 0,
    @Opt2       INT = 0, @Opt2Value INT = 0,
    @Opt3       INT = 0, @Opt3Value INT = 0,
    @Serial     BIGINT = 0,
    @ServerCode INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_BattleCore_JewelOfHarmony WHERE ServerCode = @ServerCode AND Serial = @Serial)
        UPDATE dbo.IGC_BattleCore_JewelOfHarmony
        SET Opt1 = ISNULL(@Opt1, 0), Opt1value = ISNULL(@Opt1Value, 0),
            Opt2 = ISNULL(@Opt2, 0), Opt2value = ISNULL(@Opt2Value, 0),
            Opt3 = ISNULL(@Opt3, 0), Opt3value = ISNULL(@Opt3Value, 0)
        WHERE ServerCode = @ServerCode AND Serial = @Serial;
    ELSE
        INSERT INTO dbo.IGC_BattleCore_JewelOfHarmony (ServerCode, Serial, Opt1, Opt1value, Opt2, Opt2value, Opt3, Opt3value)
        VALUES (@ServerCode, @Serial, ISNULL(@Opt1, 0), ISNULL(@Opt1Value, 0), ISNULL(@Opt2, 0), ISNULL(@Opt2Value, 0), ISNULL(@Opt3, 0), ISNULL(@Opt3Value, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_BattleCore_PetInfoCopy', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_BattleCore_PetInfoCopy];
GO
CREATE PROCEDURE dbo.[IGC_BattleCore_PetInfoCopy]
    @ItemSerial BIGINT = 0,
    @ServerCode INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.T_PetItem_Info WHERE ItemSerial = @ItemSerial)
    BEGIN
        DECLARE @Lvl INT = 1, @Exp BIGINT = 0;
        SELECT @Lvl = Pet_Level, @Exp = Pet_Exp FROM dbo.T_PetItem_Info WHERE ItemSerial = @ItemSerial;
        EXEC dbo.IGC_BattleCore_PetInfoSave @Lvl, @Exp, @ItemSerial, @ServerCode;
    END
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_BattleCore_PetInfoLoad', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_BattleCore_PetInfoLoad];
GO
CREATE PROCEDURE dbo.[IGC_BattleCore_PetInfoLoad]
    @ItemSerial BIGINT = 0,
    @ServerCode INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT Pet_Level, Pet_Exp
    FROM dbo.IGC_BattleCore_PetInfo
    WHERE ServerCode = @ServerCode AND ItemSerial = @ItemSerial;
END
GO

IF OBJECT_ID(N'dbo.IGC_BattleCore_PetInfoSave', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_BattleCore_PetInfoSave];
GO
CREATE PROCEDURE dbo.[IGC_BattleCore_PetInfoSave]
    @Level      INT = 1,
    @Exp        BIGINT = 0,
    @ItemSerial BIGINT = 0,
    @ServerCode INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_BattleCore_PetInfo WHERE ServerCode = @ServerCode AND ItemSerial = @ItemSerial)
        UPDATE dbo.IGC_BattleCore_PetInfo SET Pet_Level = ISNULL(@Level, 1), Pet_Exp = ISNULL(@Exp, 0) WHERE ServerCode = @ServerCode AND ItemSerial = @ItemSerial;
    ELSE
        INSERT INTO dbo.IGC_BattleCore_PetInfo (ServerCode, ItemSerial, Pet_Level, Pet_Exp) VALUES (@ServerCode, @ItemSerial, ISNULL(@Level, 1), ISNULL(@Exp, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_BattleCore_Set_RewardInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_BattleCore_Set_RewardInfo];
GO
CREATE PROCEDURE dbo.[IGC_BattleCore_Set_RewardInfo]
    @ServerKind      INT = 0,
    @AccountID       VARCHAR(128) = NULL,
    @Name            VARCHAR(128) = NULL,
    @ServerCode      INT = 0,
    @ContentsType    INT = 0,
    @SubContentsType INT = 0,
    @ItemCode        INT = 0,
    @ItemCount       INT = 0,
    @TakeState       INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    INSERT INTO dbo.IGC_BattleCore_Reward (ServerKind, AccountID, Name, ServerCode, ContentsType, SubContentsType, ItemCode, ItemCount, TakeState, CreatedAt)
    VALUES (ISNULL(@ServerKind, 0), LEFT(ISNULL(@AccountID, ''), 10), LEFT(ISNULL(@Name, ''), 10), ISNULL(@ServerCode, 0), ISNULL(@ContentsType, 0), ISNULL(@SubContentsType, 0), ISNULL(@ItemCode, 0), ISNULL(@ItemCount, 0), ISNULL(@TakeState, 0), GETDATE());
    SELECT CAST(1 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_ChangeCharacterName', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ChangeCharacterName];
GO
CREATE PROCEDURE dbo.IGC_ChangeCharacterName
    @AccountID VARCHAR(10),
    @OldName   VARCHAR(10),
    @NewName   VARCHAR(10)
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.Character WHERE Name = @NewName)
    BEGIN
        SELECT CAST(1 AS INT) AS Result;
        RETURN;
    END
    UPDATE dbo.Character SET Name = @NewName WHERE AccountID = @AccountID AND Name = @OldName;
    UPDATE dbo.GuildMember SET Name = @NewName WHERE Name = @OldName;
    UPDATE dbo.Guild SET G_Master = @NewName WHERE G_Master = @OldName;
    UPDATE dbo.OptionData SET Name = @NewName WHERE Name = @OldName;
    UPDATE dbo.IGC_Gens SET Name = @NewName WHERE Name = @OldName;
    SELECT CAST(0 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_ChangePartyLeader', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ChangePartyLeader];
GO
CREATE PROCEDURE dbo.[IGC_ChangePartyLeader]
    @LeaderName    VARCHAR(128) = NULL,
    @NewLeaderName VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @PartyId INT = NULL;
    SELECT @PartyId = Id FROM dbo.IGC_PartyInfo WHERE LeaderName = @LeaderName;
    IF @PartyId IS NOT NULL
    BEGIN
        UPDATE dbo.IGC_PartyMember SET IsLeader = 0 WHERE PartyId = @PartyId;
        UPDATE dbo.IGC_PartyMember SET IsLeader = 1 WHERE PartyId = @PartyId AND UserName = @NewLeaderName;
        UPDATE dbo.IGC_PartyInfo SET LeaderName = @NewLeaderName WHERE Id = @PartyId;
    END
    SELECT CAST(0 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_CheckPartyMatchingEnergyElf', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_CheckPartyMatchingEnergyElf];
GO
CREATE PROCEDURE dbo.[IGC_CheckPartyMatchingEnergyElf]
    @LeaderName VARCHAR(128) = NULL,
    @EnergyElf  INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @Req INT = 0, @Has INT = 0;
    SELECT @Req = EnergyElfRequire, @Has = IsEnergyElfInParty
    FROM dbo.IGC_PartyMatching
    WHERE PartyLeaderName = @LeaderName;

    IF @Req = 1 AND @Has = 0 AND ISNULL(@EnergyElf, 0) = 0
        SELECT CAST(1 AS INT) AS [result];
    ELSE
        SELECT CAST(0 AS INT) AS [result];
END
GO

IF OBJECT_ID(N'dbo.IGC_ConnectPartyMember', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_ConnectPartyMember];
GO
CREATE PROCEDURE dbo.[IGC_ConnectPartyMember]
    @LeaderName VARCHAR(128) = NULL,
    @MemberName VARCHAR(128) = NULL,
    @Channel    INT = 0,
    @Now        BIGINT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @PartyId INT = NULL;
    SELECT @PartyId = Id FROM dbo.IGC_PartyInfo WHERE LeaderName = @LeaderName;
    IF @PartyId IS NOT NULL
    BEGIN
        UPDATE dbo.IGC_PartyMember
        SET Channel = ISNULL(@Channel, 0), IsOnline = 1, LastChangeTime = ISNULL(@Now, 0)
        WHERE PartyId = @PartyId AND UserName = @MemberName;
        UPDATE dbo.IGC_PartyInfo SET LastUseDateConvert = ISNULL(@Now, 0) WHERE Id = @PartyId;
    END
    SELECT CAST(0 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_CreateParty', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_CreateParty];
GO
CREATE PROCEDURE dbo.[IGC_CreateParty]
    @LeaderName VARCHAR(128) = NULL,
    @Channel    INT = 0,
    @Level      INT = 1,
    @Class      INT = 0,
    @EnergyElf  INT = 0,
    @Now        BIGINT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @OldId INT = NULL;
    SELECT @OldId = Id FROM dbo.IGC_PartyInfo WHERE LeaderName = @LeaderName;
    IF @OldId IS NOT NULL
    BEGIN
        DELETE FROM dbo.IGC_PartyMember WHERE PartyId = @OldId;
        DELETE FROM dbo.IGC_PartyInfo WHERE Id = @OldId;
    END

    INSERT INTO dbo.IGC_PartyInfo (LeaderName, Channel, UserCount, LastUseDateConvert)
    VALUES (@LeaderName, ISNULL(@Channel, 0), 1, ISNULL(@Now, 0));
    DECLARE @PartyId INT = SCOPE_IDENTITY();

    INSERT INTO dbo.IGC_PartyMember (PartyId, UserName, Channel, cLevel, [Class], IsLeader, IsEnergyElf, IsMuHelperAssist, IsOnline, LastChangeTime)
    VALUES (@PartyId, @LeaderName, ISNULL(@Channel, 0), ISNULL(@Level, 1), ISNULL(@Class, 0), 1, ISNULL(@EnergyElf, 0), 0, 1, ISNULL(@Now, 0));

    SELECT CAST(0 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_DelGuildMatchingWaitState', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_DelGuildMatchingWaitState];
GO
CREATE PROCEDURE dbo.[IGC_DelGuildMatchingWaitState]
    @Name VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_GuildMatchingWait WHERE ApplicantName = @Name;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_DelPartyMember', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_DelPartyMember];
GO
CREATE PROCEDURE dbo.[IGC_DelPartyMember]
    @LeaderName VARCHAR(128) = NULL,
    @MemberName VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @PartyId INT = NULL;
    SELECT @PartyId = Id FROM dbo.IGC_PartyInfo WHERE LeaderName = @LeaderName;
    IF @PartyId IS NOT NULL
    BEGIN
        DELETE FROM dbo.IGC_PartyMember WHERE PartyId = @PartyId AND UserName = @MemberName;
        UPDATE dbo.IGC_PartyInfo
        SET UserCount = (SELECT COUNT(1) FROM dbo.IGC_PartyMember WHERE PartyId = @PartyId)
        WHERE Id = @PartyId;
    END
    SELECT CAST(0 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_DeleteAllPartyMatchingList', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_DeleteAllPartyMatchingList];
GO
CREATE PROCEDURE dbo.[IGC_DeleteAllPartyMatchingList]
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_PartyMatchingWait;
    DELETE FROM dbo.IGC_PartyMatching;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_DeleteCharacter', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_DeleteCharacter];
GO
CREATE PROCEDURE dbo.IGC_DeleteCharacter
    @Name VARCHAR(10)
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.GuildMember WHERE Name = @Name;
    DELETE FROM dbo.OptionData WHERE Name = @Name;
    DELETE FROM dbo.IGC_Muun_Inventory WHERE Name = @Name;
    DELETE FROM dbo.IGC_PentagramInfo WHERE Name = @Name;
    DELETE FROM dbo.IGC_WingCoreInfo WHERE Name = @Name;
    DELETE FROM dbo.IGC_ArtifactInfo WHERE Name = @Name;
    DELETE FROM dbo.IGC_Gens WHERE Name = @Name;
    DELETE FROM dbo.IGC_PersonalStore_Info WHERE name = @Name;
    DELETE FROM dbo.Character WHERE Name = @Name;
    SELECT CAST(1 AS INT) AS QueryResult;
END
GO

IF OBJECT_ID(N'dbo.IGC_DeleteGuideQuestInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_DeleteGuideQuestInfo];
GO
CREATE PROCEDURE dbo.[IGC_DeleteGuideQuestInfo]
    @CharacterId INT = 0,
    @QuestId     INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_GuideQuestInfo WHERE CharacterId = @CharacterId AND quest_id = @QuestId;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_DeleteGuildMatchingData', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_DeleteGuildMatchingData];
GO
CREATE PROCEDURE dbo.[IGC_DeleteGuildMatchingData]
    @GuildNum INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_GuildMatching WHERE GuildNum = @GuildNum;
    DELETE FROM dbo.IGC_GuildMatchingWait WHERE GuildNum = @GuildNum;
    SELECT CAST(0 AS INT) AS [Result];
END
GO

IF OBJECT_ID(N'dbo.IGC_DeleteMuQuestInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_DeleteMuQuestInfo];
GO
CREATE PROCEDURE dbo.[IGC_DeleteMuQuestInfo]
    @CharacterId INT = 0,
    @QuestId     INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_MuQuestInfo WHERE CharacterId = @CharacterId AND quest_id = @QuestId;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_DeleteParty', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_DeleteParty];
GO
CREATE PROCEDURE dbo.[IGC_DeleteParty]
    @LeaderName VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @PartyId INT = NULL;
    SELECT @PartyId = Id FROM dbo.IGC_PartyInfo WHERE LeaderName = @LeaderName;
    IF @PartyId IS NOT NULL
    BEGIN
        DELETE FROM dbo.IGC_PartyMember WHERE PartyId = @PartyId;
        DELETE FROM dbo.IGC_PartyInfo WHERE Id = @PartyId;
    END
    DELETE FROM dbo.IGC_PartyMatching WHERE PartyLeaderName = @LeaderName;
    DELETE FROM dbo.IGC_PartyMatchingWait WHERE LeaderName = @LeaderName;
    SELECT CAST(0 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_DeletePartyMatchingList', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_DeletePartyMatchingList];
GO
CREATE PROCEDURE dbo.[IGC_DeletePartyMatchingList]
    @LeaderName VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_PartyMatching WHERE PartyLeaderName = @LeaderName;
    DELETE FROM dbo.IGC_PartyMatchingWait WHERE LeaderName = @LeaderName;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_DeleteWaitPartyMatchingList', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_DeleteWaitPartyMatchingList];
GO
CREATE PROCEDURE dbo.[IGC_DeleteWaitPartyMatchingList]
    @MemberName VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_PartyMatchingWait WHERE MemberName = @MemberName;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_DisconnectPartyMember', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_DisconnectPartyMember];
GO
CREATE PROCEDURE dbo.[IGC_DisconnectPartyMember]
    @LeaderName VARCHAR(128) = NULL,
    @MemberName VARCHAR(128) = NULL,
    @Now        BIGINT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @PartyId INT = NULL;
    SELECT @PartyId = Id FROM dbo.IGC_PartyInfo WHERE LeaderName = @LeaderName;
    IF @PartyId IS NOT NULL
    BEGIN
        UPDATE dbo.IGC_PartyMember
        SET IsOnline = 0, LastChangeTime = ISNULL(@Now, 0)
        WHERE PartyId = @PartyId AND UserName = @MemberName;
        UPDATE dbo.IGC_PartyInfo SET LastUseDateConvert = ISNULL(@Now, 0) WHERE Id = @PartyId;
    END
    SELECT CAST(0 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_GensAbuseLoad', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GensAbuseLoad];
GO
CREATE PROCEDURE dbo.[IGC_GensAbuseLoad]
    @Name VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    SELECT TOP 10 TargetName AS [KillName], KillCount AS [KillCount]
    FROM dbo.IGC_GensAbuse
    WHERE Name = @Name
    ORDER BY KillCount DESC;
END
GO

IF OBJECT_ID(N'dbo.IGC_GensAbuseSave', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GensAbuseSave];
GO
CREATE PROCEDURE dbo.[IGC_GensAbuseSave]
    @Name       VARCHAR(128) = NULL,
    @TargetName VARCHAR(128) = NULL,
    @KillCount  INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_GensAbuse WHERE Name = @Name AND TargetName = @TargetName)
        UPDATE dbo.IGC_GensAbuse SET KillCount = ISNULL(@KillCount, 0) WHERE Name = @Name AND TargetName = @TargetName;
    ELSE
        INSERT INTO dbo.IGC_GensAbuse (Name, TargetName, KillCount) VALUES (@Name, @TargetName, ISNULL(@KillCount, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_GensAdd', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GensAdd];
GO
CREATE PROCEDURE dbo.IGC_GensAdd
    @Name            VARCHAR(10),
    @Influence       INT,
    @ReJoinDaysLimit INT
AS
BEGIN
    SET NOCOUNT ON;
    IF NOT EXISTS (SELECT 1 FROM dbo.IGC_Gens WHERE Name = @Name)
        INSERT INTO dbo.IGC_Gens (Name, Influence, Points, [Class], [Rank], Reward) VALUES (@Name, @Influence, 0, 14, 0, 0);
    SELECT CAST(0 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_GensDelete', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GensDelete];
GO
CREATE PROCEDURE dbo.IGC_GensDelete
    @Name VARCHAR(10)
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_Gens WHERE Name = @Name;
    SELECT CAST(0 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_GensLoad', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GensLoad];
GO
CREATE PROCEDURE dbo.IGC_GensLoad
    @Name VARCHAR(10)
AS
BEGIN
    SET NOCOUNT ON;
    SELECT Influence, Points, [Class], [Rank], Reward FROM dbo.IGC_Gens WHERE Name = @Name;
END
GO

IF OBJECT_ID(N'dbo.IGC_GensReward', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GensReward];
GO
CREATE PROCEDURE dbo.[IGC_GensReward]
    @Name VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    UPDATE dbo.IGC_Gens
    SET Reward = 2
    WHERE Name = @Name;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_GensRewardCheck', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GensRewardCheck];
GO
CREATE PROCEDURE dbo.[IGC_GensRewardCheck]
    @Name VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @Class INT = 0;
    DECLARE @Reward INT = 0;
    SELECT @Class = [Class], @Reward = Reward
    FROM dbo.IGC_Gens
    WHERE Name = @Name;
    SELECT ISNULL(@Class, 0) AS [Class], ISNULL(@Reward, 0) AS [Reward];
END
GO

IF OBJECT_ID(N'dbo.IGC_GensSave', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GensSave];
GO
CREATE PROCEDURE dbo.IGC_GensSave
    @Name             VARCHAR(10),
    @ContributePoints INT,
    @GensClass        INT
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_Gens WHERE Name = @Name)
        UPDATE dbo.IGC_Gens SET Points = @ContributePoints, [Class] = @GensClass WHERE Name = @Name;
    ELSE
        INSERT INTO dbo.IGC_Gens (Name, Influence, Points, [Class], [Rank], Reward) VALUES (@Name, 0, @ContributePoints, @GensClass, 0, 0);
END
GO

IF OBJECT_ID(N'dbo.IGC_GetGremoryCaseSerial', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GetGremoryCaseSerial];
GO
CREATE PROCEDURE dbo.IGC_GetGremoryCaseSerial
    @Count INT
AS
BEGIN
    SET NOCOUNT ON;
    IF @Count < 1 SET @Count = 1;
    DECLARE @StartSerial BIGINT = 1;
    BEGIN TRANSACTION;
    SELECT @StartSerial = GremorySerial FROM dbo.GameServerInfo WITH (UPDLOCK, HOLDLOCK) WHERE Number = 0;
    UPDATE dbo.GameServerInfo SET GremorySerial = @StartSerial + @Count WHERE Number = 0;
    COMMIT TRANSACTION;
    SELECT @StartSerial AS GremorySerial;
END
GO

IF OBJECT_ID(N'dbo.IGC_GetGuildMatchingAcceptNRejectInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GetGuildMatchingAcceptNRejectInfo];
GO
CREATE PROCEDURE dbo.[IGC_GetGuildMatchingAcceptNRejectInfo]
    @Name VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    SELECT [State] FROM dbo.IGC_GuildMatchingWait WHERE ApplicantName = @Name;
END
GO

IF OBJECT_ID(N'dbo.IGC_GetGuildMatchingList', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GetGuildMatchingList];
GO
CREATE PROCEDURE dbo.[IGC_GetGuildMatchingList]
    @Page     INT = 1,
    @PageSize INT = 9
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @Offset INT = CASE WHEN ISNULL(@Page, 1) > 1 THEN (@Page - 1) * ISNULL(@PageSize, 9) ELSE 0 END;
    SELECT identNo, GuildName, GuildMasterName, GuildNum, GuildMasterLevel, GuildMemberCnt, Memo, GensType, [Description], ReqMinLevel, ReqMaxLevel, GuildAverageLevel
    FROM dbo.IGC_GuildMatching
    ORDER BY identNo DESC
    OFFSET @Offset ROWS FETCH NEXT ISNULL(@PageSize, 9) ROWS ONLY;
END
GO

IF OBJECT_ID(N'dbo.IGC_GetGuildMatchingListCount', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GetGuildMatchingListCount];
GO
CREATE PROCEDURE dbo.[IGC_GetGuildMatchingListCount]
AS
BEGIN
    SET NOCOUNT ON;
    SELECT COUNT(1) AS [Count] FROM dbo.IGC_GuildMatching;
END
GO

IF OBJECT_ID(N'dbo.IGC_GetGuildMatchingListKeyword', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GetGuildMatchingListKeyword];
GO
CREATE PROCEDURE dbo.[IGC_GetGuildMatchingListKeyword]
    @Page     INT = 1,
    @PageSize INT = 9,
    @Keyword  VARCHAR(128) = ''
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @Offset INT = CASE WHEN ISNULL(@Page, 1) > 1 THEN (@Page - 1) * ISNULL(@PageSize, 9) ELSE 0 END;
    SELECT identNo, GuildName, GuildMasterName, GuildNum, GuildMasterLevel, GuildMemberCnt, Memo, GensType, [Description], ReqMinLevel, ReqMaxLevel, GuildAverageLevel
    FROM dbo.IGC_GuildMatching
    WHERE GuildName LIKE '%' + ISNULL(@Keyword, '') + '%' OR Memo LIKE '%' + ISNULL(@Keyword, '') + '%' OR [Description] LIKE '%' + ISNULL(@Keyword, '') + '%'
    ORDER BY identNo DESC
    OFFSET @Offset ROWS FETCH NEXT ISNULL(@PageSize, 9) ROWS ONLY;
END
GO

IF OBJECT_ID(N'dbo.IGC_GetGuildMatchingRegCheck', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GetGuildMatchingRegCheck];
GO
CREATE PROCEDURE dbo.[IGC_GetGuildMatchingRegCheck]
    @GuildNum INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT COUNT(1) AS [Count] FROM dbo.IGC_GuildMatching WHERE GuildNum = @GuildNum;
END
GO

IF OBJECT_ID(N'dbo.IGC_GetGuildMatchingWaitState', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GetGuildMatchingWaitState];
GO
CREATE PROCEDURE dbo.[IGC_GetGuildMatchingWaitState]
    @Name  VARCHAR(128) = NULL,
    @Dummy INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT [State] FROM dbo.IGC_GuildMatchingWait WHERE ApplicantName = @Name;
END
GO

IF OBJECT_ID(N'dbo.IGC_GetGuildMatchingWaitStateList', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GetGuildMatchingWaitStateList];
GO
CREATE PROCEDURE dbo.[IGC_GetGuildMatchingWaitStateList]
    @Name VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    SELECT g.GuildName, g.GuildMasterName
    FROM dbo.IGC_GuildMatchingWait w
    INNER JOIN dbo.IGC_GuildMatching g ON g.GuildNum = w.GuildNum
    WHERE w.ApplicantName = @Name;
END
GO

IF OBJECT_ID(N'dbo.IGC_GetPartyMatchingLeaderTitle', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GetPartyMatchingLeaderTitle];
GO
CREATE PROCEDURE dbo.[IGC_GetPartyMatchingLeaderTitle]
    @LeaderName VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    SELECT Title FROM dbo.IGC_PartyMatching WHERE PartyLeaderName = @LeaderName;
END
GO

IF OBJECT_ID(N'dbo.IGC_GetPartyMatchingList', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GetPartyMatchingList];
GO
CREATE PROCEDURE dbo.[IGC_GetPartyMatchingList]
    @Page     INT = 1,
    @PageSize INT = 6
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @Offset INT = CASE WHEN ISNULL(@Page, 1) > 1 THEN (@Page - 1) * ISNULL(@PageSize, 6) ELSE 0 END;
    SELECT PartyLeaderName, Title, MinLevel, MaxLevel, CurMemberCount, UsePassWord, GensType
    FROM dbo.IGC_PartyMatching
    ORDER BY PartyLeaderName
    OFFSET @Offset ROWS FETCH NEXT ISNULL(@PageSize, 6) ROWS ONLY;
END
GO

IF OBJECT_ID(N'dbo.IGC_GetPartyMatchingListCount', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GetPartyMatchingListCount];
GO
CREATE PROCEDURE dbo.[IGC_GetPartyMatchingListCount]
AS
BEGIN
    SET NOCOUNT ON;
    SELECT COUNT(1) AS [Count] FROM dbo.IGC_PartyMatching;
END
GO

IF OBJECT_ID(N'dbo.IGC_GetPartyMatchingListJoinAble', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GetPartyMatchingListJoinAble];
GO
CREATE PROCEDURE dbo.[IGC_GetPartyMatchingListJoinAble]
    @Level     INT = 1,
    @GensType  INT = 0,
    @EnergyElf INT = 0,
    @Page      INT = 1,
    @PageSize  INT = 6
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @Offset INT = CASE WHEN ISNULL(@Page, 1) > 1 THEN (@Page - 1) * ISNULL(@PageSize, 6) ELSE 0 END;
    SELECT PartyLeaderName, Title, MinLevel, MaxLevel, CurMemberCount, UsePassWord, GensType
    FROM dbo.IGC_PartyMatching
    WHERE CurMemberCount < 5
      AND @Level BETWEEN MinLevel AND MaxLevel
      AND (GensType = 0 OR GensType = @GensType)
      AND (EnergyElfRequire = 0 OR IsEnergyElfInParty = 1 OR @EnergyElf = 1)
    ORDER BY PartyLeaderName
    OFFSET @Offset ROWS FETCH NEXT ISNULL(@PageSize, 6) ROWS ONLY;
END
GO

IF OBJECT_ID(N'dbo.IGC_GetPartyMatchingListJoinAbleTotalCount', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GetPartyMatchingListJoinAbleTotalCount];
GO
CREATE PROCEDURE dbo.[IGC_GetPartyMatchingListJoinAbleTotalCount]
    @Level     INT = 1,
    @GensType  INT = 0,
    @EnergyElf INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT COUNT(1) AS [Count]
    FROM dbo.IGC_PartyMatching
    WHERE CurMemberCount < 5
      AND @Level BETWEEN MinLevel AND MaxLevel
      AND (GensType = 0 OR GensType = @GensType)
      AND (EnergyElfRequire = 0 OR IsEnergyElfInParty = 1 OR @EnergyElf = 1);
END
GO

IF OBJECT_ID(N'dbo.IGC_GetPartyMatchingListKeyword', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GetPartyMatchingListKeyword];
GO
CREATE PROCEDURE dbo.[IGC_GetPartyMatchingListKeyword]
    @Page     INT = 1,
    @PageSize INT = 6,
    @Keyword  VARCHAR(128) = ''
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @Offset INT = CASE WHEN ISNULL(@Page, 1) > 1 THEN (@Page - 1) * ISNULL(@PageSize, 6) ELSE 0 END;
    SELECT PartyLeaderName, Title, MinLevel, MaxLevel, CurMemberCount, UsePassWord, GensType
    FROM dbo.IGC_PartyMatching
    WHERE Title LIKE '%' + ISNULL(@Keyword, '') + '%' OR PartyLeaderName LIKE '%' + ISNULL(@Keyword, '') + '%'
    ORDER BY PartyLeaderName
    OFFSET @Offset ROWS FETCH NEXT ISNULL(@PageSize, 6) ROWS ONLY;
END
GO

IF OBJECT_ID(N'dbo.IGC_GetPartyMatchingPassWordInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GetPartyMatchingPassWordInfo];
GO
CREATE PROCEDURE dbo.[IGC_GetPartyMatchingPassWordInfo]
    @LeaderName VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    SELECT Title, [PassWord], UsePassWord, AcceptType, MinLevel, MaxLevel, GensType
    FROM dbo.IGC_PartyMatching
    WHERE PartyLeaderName = @LeaderName;
END
GO

IF OBJECT_ID(N'dbo.IGC_GetPartyMatchingRandom', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GetPartyMatchingRandom];
GO
CREATE PROCEDURE dbo.[IGC_GetPartyMatchingRandom]
    @Level     INT = 1,
    @EnergyElf INT = 0,
    @GensType  INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT TOP 1 PartyLeaderName, Title, MinLevel, MaxLevel, CurMemberCount, UsePassWord, GensType
    FROM dbo.IGC_PartyMatching
    WHERE CurMemberCount < 5
      AND UsePassWord = 0
      AND AcceptType = 0
      AND @Level BETWEEN MinLevel AND MaxLevel
      AND (GensType = 0 OR GensType = @GensType)
      AND (EnergyElfRequire = 0 OR IsEnergyElfInParty = 1 OR @EnergyElf = 1)
    ORDER BY NEWID();
END
GO

IF OBJECT_ID(N'dbo.IGC_GetPartyMatchingWaitList', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GetPartyMatchingWaitList];
GO
CREATE PROCEDURE dbo.[IGC_GetPartyMatchingWaitList]
    @MemberName VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    SELECT LeaderName FROM dbo.IGC_PartyMatchingWait WHERE MemberName = @MemberName;
END
GO

IF OBJECT_ID(N'dbo.IGC_GetPartyMatchingWaitListForLeader', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GetPartyMatchingWaitListForLeader];
GO
CREATE PROCEDURE dbo.[IGC_GetPartyMatchingWaitListForLeader]
    @LeaderName VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    SELECT MemberName, [Class], MemberLevel, JoinType
    FROM dbo.IGC_PartyMatchingWait
    WHERE LeaderName = @LeaderName;
END
GO

IF OBJECT_ID(N'dbo.IGC_GetPartyMatchingWaitMemberInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GetPartyMatchingWaitMemberInfo];
GO
CREATE PROCEDURE dbo.[IGC_GetPartyMatchingWaitMemberInfo]
    @MemberName VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    SELECT [Class], MemberLevel, MemberEnergyElf, MemberMuHelperAssist
    FROM dbo.IGC_PartyMatchingWait
    WHERE MemberName = @MemberName;
END
GO

IF OBJECT_ID(N'dbo.IGC_GetWaitGuildMatching', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GetWaitGuildMatching];
GO
CREATE PROCEDURE dbo.[IGC_GetWaitGuildMatching]
    @GuildNum INT = 0,
    @State    INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT ApplicantClass, ApplicantLevel, ApplicantName
    FROM dbo.IGC_GuildMatchingWait
    WHERE GuildNum = @GuildNum AND [State] = @State;
END
GO

IF OBJECT_ID(N'dbo.IGC_GremoryCaseChkLimitedCnt', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GremoryCaseChkLimitedCnt];
GO
CREATE PROCEDURE dbo.[IGC_GremoryCaseChkLimitedCnt]
    @AccountID VARCHAR(10),
    @Name      VARCHAR(10),
    @GCType    INT
AS
BEGIN
    SET NOCOUNT ON;

    DECLARE @MaxCnt INT = CASE WHEN @GCType = 4 THEN 150 ELSE 50 END;

    ;WITH Ranked AS
    (
        SELECT Id,
               ROW_NUMBER() OVER (ORDER BY ReceiveDate DESC, Id DESC) AS rn
        FROM dbo.IGC_GremoryCase
        WHERE AccountID = @AccountID
          AND StorageType = @GCType
          AND UsedFlag = 0
          AND (@GCType = 1 OR Name = @Name)
    )
    UPDATE gc
    SET gc.UsedFlag = 3
    FROM dbo.IGC_GremoryCase AS gc
    INNER JOIN Ranked AS r ON r.Id = gc.Id
    WHERE r.rn > @MaxCnt;
END
GO

IF OBJECT_ID(N'dbo.IGC_GremoryCaseDelete', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GremoryCaseDelete];
GO
CREATE PROCEDURE dbo.[IGC_GremoryCaseDelete]
    @GCType          INT,
    @AccountID       VARCHAR(10),
    @Name            VARCHAR(10),
    @ItemType        INT,
    @ItemIndex       INT,
    @Level           INT,
    @Serial          BIGINT,
    @RecvDateConvert BIGINT,
    @UsedInfo        INT
AS
BEGIN
    SET NOCOUNT ON;

    UPDATE TOP (1) dbo.IGC_GremoryCase
    SET UsedFlag = ISNULL(@UsedInfo, 2)
    WHERE AccountID = @AccountID
      AND StorageType = @GCType
      AND (@GCType = 1 OR Name = @Name)
      AND ItemType = @ItemType
      AND ItemIndex = @ItemIndex
      AND ItemLevel = @Level
      AND Serial = @Serial
      AND ReceiveDate = @RecvDateConvert
      AND UsedFlag = 0;

    SELECT CAST(0 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_GremoryCaseGetCnt', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GremoryCaseGetCnt];
GO
CREATE PROCEDURE dbo.[IGC_GremoryCaseGetCnt]
    @AccountID VARCHAR(10),
    @Name      VARCHAR(10),
    @GCType    INT
AS
BEGIN
    SET NOCOUNT ON;

    DECLARE @MaxCnt INT = CASE WHEN @GCType = 4 THEN 150 ELSE 50 END;

    SELECT CAST(CASE WHEN @MaxCnt - COUNT(*) > 0 THEN @MaxCnt - COUNT(*) ELSE 0 END AS INT) AS [EmptySpace]
    FROM dbo.IGC_GremoryCase
    WHERE AccountID = @AccountID
      AND StorageType = @GCType
      AND UsedFlag = 0
      AND (@GCType = 1 OR Name = @Name);
END
GO

IF OBJECT_ID(N'dbo.IGC_GremoryCaseInsert', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GremoryCaseInsert];
GO
CREATE PROCEDURE dbo.[IGC_GremoryCaseInsert]
    @GCType                INT,
    @GiveType              INT,
    @AccountID             VARCHAR(10),
    @Name                  VARCHAR(10),
    @ItemType              INT,
    @ItemIndex             INT,
    @Level                 INT,
    @ItemDur               INT,
    @Skill                 INT,
    @Luck                  INT,
    @Opt                   INT,
    @SetOpt                INT,
    @ItemOptionEx          INT,
    @ItemJOHOption         INT,
    @NewOpt                INT,
    @BonusSocketOpt        INT,
    @SocketOpt1            INT,
    @SocketOpt2            INT,
    @SocketOpt3            INT,
    @SocketOpt4            INT,
    @SocketOpt5            INT,
    @OptSlot1              INT,
    @OptSlot2              INT,
    @OptSlot3              INT,
    @Serial                BIGINT,
    @RecvExpirePeriod      BIGINT,
    @ItemExpirePeriod      BIGINT,
    @RecvDateConvert       BIGINT,
    @RecvExpireDateConvert BIGINT,
    @ItemExpireDateConvert BIGINT,
    @ItemSerial            BIGINT
AS
BEGIN
    SET NOCOUNT ON;

    INSERT INTO dbo.IGC_GremoryCase
    (
        AccountID, Name, StorageType, RewardSource,
        ItemType, ItemIndex, ItemLevel, ItemDur,
        ItemSkill, ItemLuck, ItemOpt, ItemSet,
        ItemOptEx, ItemJoH, NewOpt, ItemBonus,
        SocketOpt1, SocketOpt2, SocketOpt3, SocketOpt4, SocketOpt5,
        OptSlot1, OptSlot2, OptSlot3,
        Serial, RecvExpirePeriod, ItemExpirePeriod,
        ReceiveDate, ExpireDate, ItemExpireDate, ItemSerial, UsedFlag
    )
    VALUES
    (
        @AccountID, @Name, @GCType, @GiveType,
        @ItemType, @ItemIndex, @Level, @ItemDur,
        @Skill, @Luck, @Opt, @SetOpt,
        @ItemOptionEx, @ItemJOHOption, @NewOpt, @BonusSocketOpt,
        @SocketOpt1, @SocketOpt2, @SocketOpt3, @SocketOpt4, @SocketOpt5,
        @OptSlot1, @OptSlot2, @OptSlot3,
        @Serial, @RecvExpirePeriod, @ItemExpirePeriod,
        @RecvDateConvert, @RecvExpireDateConvert, @ItemExpireDateConvert, @ItemSerial, 0
    );

    SELECT CAST(0 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_GremoryCaseItemRecv', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GremoryCaseItemRecv];
GO
CREATE PROCEDURE dbo.[IGC_GremoryCaseItemRecv]
    @GCType          INT,
    @AccountID       VARCHAR(10),
    @Name            VARCHAR(10),
    @ItemType        INT,
    @ItemIndex       INT,
    @Level           INT,
    @Serial          BIGINT,
    @RecvDateConvert BIGINT,
    @UsedInfo        INT
AS
BEGIN
    SET NOCOUNT ON;

    UPDATE TOP (1) dbo.IGC_GremoryCase
    SET UsedFlag = ISNULL(@UsedInfo, 1)
    WHERE AccountID = @AccountID
      AND StorageType = @GCType
      AND (@GCType = 1 OR Name = @Name)
      AND ItemType = @ItemType
      AND ItemIndex = @ItemIndex
      AND ItemLevel = @Level
      AND Serial = @Serial
      AND ReceiveDate = @RecvDateConvert
      AND UsedFlag = 0;

    SELECT CAST(CASE WHEN @@ROWCOUNT > 0 THEN 0 ELSE 1 END AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_GremoryCaseSelect', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GremoryCaseSelect];
GO
CREATE PROCEDURE dbo.[IGC_GremoryCaseSelect]
    @AccountID VARCHAR(10),
    @Name      VARCHAR(10),
    @GCType    INT
AS
BEGIN
    SET NOCOUNT ON;

    SELECT
        CAST(ROW_NUMBER() OVER (ORDER BY Id ASC) - 1 AS INT) AS [GremoryCaseIndex],
        CAST(StorageType AS INT) AS [GCType],
        CAST(RewardSource AS INT) AS [GiveType],
        CAST(ItemType AS INT) AS [ItemType],
        CAST(ItemIndex AS INT) AS [ItemIndex],
        CAST(ItemLevel AS INT) AS [Level],
        CAST(ItemDur AS INT) AS [ItemDur],
        CAST(ItemSkill AS INT) AS [Skill],
        CAST(ItemLuck AS INT) AS [Luck],
        CAST(ItemOpt AS INT) AS [Opt],
        CAST(ItemSet AS INT) AS [SetOpt],
        CAST(ItemOptEx AS INT) AS [ItemOptionEx],
        CAST(ItemJoH AS INT) AS [ItemJOHOption],
        CAST(NewOpt AS INT) AS [NewOpt],
        CAST(ItemBonus AS INT) AS [BonusSocketOpt],
        CAST(SocketOpt1 AS INT) AS [SocketOpt1],
        CAST(SocketOpt2 AS INT) AS [SocketOpt2],
        CAST(SocketOpt3 AS INT) AS [SocketOpt3],
        CAST(SocketOpt4 AS INT) AS [SocketOpt4],
        CAST(SocketOpt5 AS INT) AS [SocketOpt5],
        CAST(OptSlot1 AS INT) AS [OptSlot1],
        CAST(OptSlot2 AS INT) AS [OptSlot2],
        CAST(OptSlot3 AS INT) AS [OptSlot3],
        CAST(Serial AS BIGINT) AS [Serial],
        CAST(ReceiveDate AS BIGINT) AS [RecvDateConvert],
        CAST(ExpireDate AS BIGINT) AS [RecvExpireDateConvert],
        CAST(ItemExpireDate AS BIGINT) AS [ItemExpireDateConvert],
        CAST(ItemSerial AS BIGINT) AS [ItemSerial]
    FROM dbo.IGC_GremoryCase
    WHERE AccountID = @AccountID
      AND StorageType = @GCType
      AND UsedFlag = 0
      AND (@GCType = 1 OR Name = @Name)
    ORDER BY Id ASC;
END
GO

IF OBJECT_ID(N'dbo.IGC_GuildMemberBuffDelete', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_GuildMemberBuffDelete];
GO
CREATE PROCEDURE dbo.IGC_GuildMemberBuffDelete
    @GuildNumber INT
AS
BEGIN
    SET NOCOUNT ON;
    UPDATE dbo.Guild SET G_Buff = 0 WHERE Number = @GuildNumber;
END
GO

IF OBJECT_ID(N'dbo.IGC_IBS_CheckGiftTarget', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_IBS_CheckGiftTarget];
GO
CREATE PROCEDURE dbo.IGC_IBS_CheckGiftTarget
    @TargetName VARCHAR(10)
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.Character WHERE Name = @TargetName)
        SELECT CAST(1 AS INT) AS Result;
    ELSE
        SELECT CAST(3 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_InsertGuildMatchingList', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_InsertGuildMatchingList];
GO
CREATE PROCEDURE dbo.[IGC_InsertGuildMatchingList]
    @GuildName         VARCHAR(128) = NULL,
    @GuildMasterName   VARCHAR(128) = NULL,
    @GuildNum          INT = 0,
    @GuildMasterLevel  INT = 1,
    @GuildMemberCnt    INT = 1,
    @Memo              VARCHAR(128) = '',
    @GensType          INT = 0,
    @Description       VARCHAR(128) = '',
    @ReqMinLevel       INT = 1,
    @ReqMaxLevel       INT = 1800,
    @GuildAverageLevel INT = 1
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_GuildMatching WHERE GuildNum = @GuildNum)
        UPDATE dbo.IGC_GuildMatching
        SET GuildName = LEFT(ISNULL(@GuildName, ''), 8),
            GuildMasterName = LEFT(ISNULL(@GuildMasterName, ''), 10),
            GuildMasterLevel = ISNULL(@GuildMasterLevel, 1),
            GuildMemberCnt = ISNULL(@GuildMemberCnt, 1),
            Memo = LEFT(ISNULL(@Memo, ''), 40),
            GensType = ISNULL(@GensType, 0),
            [Description] = LEFT(ISNULL(@Description, ''), 100),
            ReqMinLevel = ISNULL(@ReqMinLevel, 1),
            ReqMaxLevel = ISNULL(@ReqMaxLevel, 1800),
            GuildAverageLevel = ISNULL(@GuildAverageLevel, 1)
        WHERE GuildNum = @GuildNum;
    ELSE
        INSERT INTO dbo.IGC_GuildMatching (GuildNum, GuildName, GuildMasterName, GuildMasterLevel, GuildMemberCnt, Memo, GensType, [Description], ReqMinLevel, ReqMaxLevel, GuildAverageLevel)
        VALUES (@GuildNum, LEFT(ISNULL(@GuildName, ''), 8), LEFT(ISNULL(@GuildMasterName, ''), 10), ISNULL(@GuildMasterLevel, 1), ISNULL(@GuildMemberCnt, 1), LEFT(ISNULL(@Memo, ''), 40), ISNULL(@GensType, 0), LEFT(ISNULL(@Description, ''), 100), ISNULL(@ReqMinLevel, 1), ISNULL(@ReqMaxLevel, 1800), ISNULL(@GuildAverageLevel, 1));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_InsertGuildMatchingWaitList', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_InsertGuildMatchingWaitList];
GO
CREATE PROCEDURE dbo.[IGC_InsertGuildMatchingWaitList]
    @GuildNum       INT = 0,
    @ApplicantName  VARCHAR(128) = NULL,
    @ApplicantClass INT = 0,
    @ApplicantLevel INT = 1,
    @State          INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_GuildMatchingWait WHERE ApplicantName = @ApplicantName;
    INSERT INTO dbo.IGC_GuildMatchingWait (GuildNum, ApplicantName, ApplicantClass, ApplicantLevel, [State])
    VALUES (@GuildNum, @ApplicantName, ISNULL(@ApplicantClass, 0), ISNULL(@ApplicantLevel, 1), ISNULL(@State, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_InsertPartyMatchingList', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_InsertPartyMatchingList];
GO
CREATE PROCEDURE dbo.[IGC_InsertPartyMatchingList]
    @LeaderName         VARCHAR(128) = NULL,
    @Title              VARCHAR(128) = NULL,
    @Password           VARCHAR(128) = NULL,
    @MinLevel           INT = 1,
    @MaxLevel           INT = 1800,
    @Count              INT = 1,
    @IsEnergyElfInParty INT = 0,
    @UsePassword        INT = 0,
    @AcceptType         INT = 0,
    @Channel            INT = 0,
    @GensType           INT = 0,
    @EnergyElfRequire   INT = 0,
    @LeaderLevel        INT = 1,
    @LeaderClass        INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_PartyMatching WHERE PartyLeaderName = @LeaderName)
        UPDATE dbo.IGC_PartyMatching
        SET Title = ISNULL(@Title, ''), [PassWord] = ISNULL(@Password, ''),
            MinLevel = ISNULL(@MinLevel, 1), MaxLevel = ISNULL(@MaxLevel, 1800),
            CurMemberCount = ISNULL(@Count, 1), IsEnergyElfInParty = ISNULL(@IsEnergyElfInParty, 0),
            UsePassWord = ISNULL(@UsePassword, 0), AcceptType = ISNULL(@AcceptType, 0),
            Channel = ISNULL(@Channel, 0), GensType = ISNULL(@GensType, 0),
            EnergyElfRequire = ISNULL(@EnergyElfRequire, 0), LeaderLevel = ISNULL(@LeaderLevel, 1),
            LeaderClass = ISNULL(@LeaderClass, 0)
        WHERE PartyLeaderName = @LeaderName;
    ELSE
        INSERT INTO dbo.IGC_PartyMatching (PartyLeaderName, Title, [PassWord], MinLevel, MaxLevel, CurMemberCount, IsEnergyElfInParty, UsePassWord, AcceptType, Channel, GensType, EnergyElfRequire, LeaderLevel, LeaderClass)
        VALUES (@LeaderName, ISNULL(@Title, ''), ISNULL(@Password, ''), ISNULL(@MinLevel, 1), ISNULL(@MaxLevel, 1800), ISNULL(@Count, 1), ISNULL(@IsEnergyElfInParty, 0), ISNULL(@UsePassword, 0), ISNULL(@AcceptType, 0), ISNULL(@Channel, 0), ISNULL(@GensType, 0), ISNULL(@EnergyElfRequire, 0), ISNULL(@LeaderLevel, 1), ISNULL(@LeaderClass, 0));
    SELECT CAST(0 AS INT) AS [result];
END
GO

IF OBJECT_ID(N'dbo.IGC_InsertWaitPartyMatching', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_InsertWaitPartyMatching];
GO
CREATE PROCEDURE dbo.[IGC_InsertWaitPartyMatching]
    @LeaderName     VARCHAR(128) = NULL,
    @MemberName     VARCHAR(128) = NULL,
    @Class          INT = 0,
    @Level          INT = 1,
    @DBNumber       INT = 0,
    @EnergyElf      INT = 0,
    @MuHelperAssist INT = 0,
    @JoinType       INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_PartyMatchingWait WHERE MemberName = @MemberName;
    INSERT INTO dbo.IGC_PartyMatchingWait (LeaderName, MemberName, [Class], MemberLevel, DBNumber, MemberEnergyElf, MemberMuHelperAssist, JoinType)
    VALUES (@LeaderName, @MemberName, ISNULL(@Class, 0), ISNULL(@Level, 1), ISNULL(@DBNumber, 0), ISNULL(@EnergyElf, 0), ISNULL(@MuHelperAssist, 0), ISNULL(@JoinType, 0));
    SELECT CAST(0 AS INT) AS [result];
END
GO

IF OBJECT_ID(N'dbo.IGC_IsApplicantListGuildMatching', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_IsApplicantListGuildMatching];
GO
CREATE PROCEDURE dbo.[IGC_IsApplicantListGuildMatching]
    @GuildNum INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_GuildMatchingWait WHERE GuildNum = @GuildNum AND [State] = 0)
        SELECT CAST(1 AS INT) AS [result];
    ELSE
        SELECT CAST(0 AS INT) AS [result];
END
GO

IF OBJECT_ID(N'dbo.IGC_LoadPartyInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_LoadPartyInfo];
GO
CREATE PROCEDURE dbo.[IGC_LoadPartyInfo]
AS
BEGIN
    SET NOCOUNT ON;
    SELECT Id, LeaderName, UserCount, LastUseDateConvert
    FROM dbo.IGC_PartyInfo;
END
GO

IF OBJECT_ID(N'dbo.IGC_LoadPartyMemberInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_LoadPartyMemberInfo];
GO
CREATE PROCEDURE dbo.[IGC_LoadPartyMemberInfo]
    @PartyId INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT UserName, cLevel, [Class], IsLeader, IsEnergyElf, IsMuHelperAssist
    FROM dbo.IGC_PartyMember
    WHERE PartyId = @PartyId;
END
GO

IF OBJECT_ID(N'dbo.IGC_LuckyItemDelete', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_LuckyItemDelete];
GO
CREATE PROCEDURE dbo.[IGC_LuckyItemDelete]
    @Name       VARCHAR(128) = NULL,
    @ItemCode   INT = 0,
    @ItemSerial BIGINT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_LuckyItem
    WHERE Name = @Name AND ItemCode = @ItemCode AND ItemSerial = @ItemSerial;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_LuckyItemInsert', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_LuckyItemInsert];
GO
CREATE PROCEDURE dbo.[IGC_LuckyItemInsert]
    @UserGuid        INT = 0,
    @Name            VARCHAR(128) = NULL,
    @ItemCode        INT = 0,
    @ItemSerial      BIGINT = 0,
    @DurabilitySmall INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_LuckyItem WHERE Name = @Name AND ItemCode = @ItemCode AND ItemSerial = @ItemSerial)
        UPDATE dbo.IGC_LuckyItem
        SET UserGuid = ISNULL(@UserGuid, 0), DurabilitySmall = ISNULL(@DurabilitySmall, 0)
        WHERE Name = @Name AND ItemCode = @ItemCode AND ItemSerial = @ItemSerial;
    ELSE
        INSERT INTO dbo.IGC_LuckyItem (UserGuid, Name, ItemCode, ItemSerial, DurabilitySmall)
        VALUES (ISNULL(@UserGuid, 0), @Name, ISNULL(@ItemCode, 0), ISNULL(@ItemSerial, 0), ISNULL(@DurabilitySmall, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_LuckyItemSelect', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_LuckyItemSelect];
GO
CREATE PROCEDURE dbo.[IGC_LuckyItemSelect]
    @Name VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    SELECT ItemCode, ItemSerial, DurabilitySmall
    FROM dbo.IGC_LuckyItem
    WHERE Name = @Name;
END
GO

IF OBJECT_ID(N'dbo.IGC_MineSystem_Delete_UPTUserInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_MineSystem_Delete_UPTUserInfo];
GO
CREATE PROCEDURE dbo.[IGC_MineSystem_Delete_UPTUserInfo]
    @Name VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_MineSystem WHERE Name = @Name;
    SELECT CAST(1 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_MineSystem_Insert_UPTUserInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_MineSystem_Insert_UPTUserInfo];
GO
CREATE PROCEDURE dbo.[IGC_MineSystem_Insert_UPTUserInfo]
    @Name         VARCHAR(128) = NULL,
    @TwinkleType  INT = 0,
    @CurrentStage INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_MineSystem WHERE Name = @Name)
        UPDATE dbo.IGC_MineSystem SET TwinkleType = ISNULL(@TwinkleType, 0), CurrentStage = ISNULL(@CurrentStage, 0) WHERE Name = @Name;
    ELSE
        INSERT INTO dbo.IGC_MineSystem (Name, TwinkleType, CurrentStage) VALUES (@Name, ISNULL(@TwinkleType, 0), ISNULL(@CurrentStage, 0));
    SELECT CAST(1 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_MineSystem_Select_UPTUserInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_MineSystem_Select_UPTUserInfo];
GO
CREATE PROCEDURE dbo.[IGC_MineSystem_Select_UPTUserInfo]
    @Name VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    SELECT Name AS CharacterName, TwinkleType, CurrentStage
    FROM dbo.IGC_MineSystem
    WHERE Name = @Name;
END
GO

IF OBJECT_ID(N'dbo.IGC_PartyMatchingInfoLoad', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_PartyMatchingInfoLoad];
GO
CREATE PROCEDURE dbo.[IGC_PartyMatchingInfoLoad]
    @Name VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    SELECT Title, [PassWord], MinLevel, MaxLevel, UsePassWord, AcceptType, EnergyElfRequire
    FROM dbo.IGC_PartyMatchingSettings
    WHERE Name = @Name;
END
GO

IF OBJECT_ID(N'dbo.IGC_PartyMatchingInfoSave', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_PartyMatchingInfoSave];
GO
CREATE PROCEDURE dbo.[IGC_PartyMatchingInfoSave]
    @Name             VARCHAR(128) = NULL,
    @Title            VARCHAR(128) = NULL,
    @Password         VARCHAR(128) = NULL,
    @MinLevel         INT = 1,
    @MaxLevel         INT = 1800,
    @UsePassword      INT = 0,
    @AcceptType       INT = 0,
    @EnergyElfRequire INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_PartyMatchingSettings WHERE Name = @Name)
        UPDATE dbo.IGC_PartyMatchingSettings
        SET Title = ISNULL(@Title, ''), [PassWord] = ISNULL(@Password, ''),
            MinLevel = ISNULL(@MinLevel, 1), MaxLevel = ISNULL(@MaxLevel, 1800),
            UsePassWord = ISNULL(@UsePassword, 0), AcceptType = ISNULL(@AcceptType, 0),
            EnergyElfRequire = ISNULL(@EnergyElfRequire, 0)
        WHERE Name = @Name;
    ELSE
        INSERT INTO dbo.IGC_PartyMatchingSettings (Name, Title, [PassWord], MinLevel, MaxLevel, UsePassWord, AcceptType, EnergyElfRequire)
        VALUES (@Name, ISNULL(@Title, ''), ISNULL(@Password, ''), ISNULL(@MinLevel, 1), ISNULL(@MaxLevel, 1800), ISNULL(@UsePassword, 0), ISNULL(@AcceptType, 0), ISNULL(@EnergyElfRequire, 0));
    SELECT CAST(0 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_PeriodBuffDelete', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_PeriodBuffDelete];
GO
CREATE PROCEDURE dbo.[IGC_PeriodBuffDelete]
    @Name      VARCHAR(128) = NULL,
    @BuffIndex INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_PeriodBuff WHERE Name = @Name AND BuffIndex = @BuffIndex;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_PeriodBuffInsert', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_PeriodBuffInsert];
GO
CREATE PROCEDURE dbo.[IGC_PeriodBuffInsert]
    @Name        VARCHAR(128) = NULL,
    @BuffIndex   INT = 0,
    @EffectType1 INT = 0,
    @EffectType2 INT = 0,
    @Duration    INT = 0,
    @ExpireDate  BIGINT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_PeriodBuff WHERE Name = @Name AND BuffIndex = @BuffIndex)
        UPDATE dbo.IGC_PeriodBuff
        SET EffectType1 = ISNULL(@EffectType1, 0), EffectType2 = ISNULL(@EffectType2, 0), Duration = ISNULL(@Duration, 0), ExpireDate = ISNULL(@ExpireDate, 0)
        WHERE Name = @Name AND BuffIndex = @BuffIndex;
    ELSE
        INSERT INTO dbo.IGC_PeriodBuff (Name, BuffIndex, EffectType1, EffectValue1, EffectType2, EffectValue2, Duration, ExpireDate)
        VALUES (@Name, ISNULL(@BuffIndex, 0), ISNULL(@EffectType1, 0), 0, ISNULL(@EffectType2, 0), 0, ISNULL(@Duration, 0), ISNULL(@ExpireDate, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_PeriodBuffSelect', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_PeriodBuffSelect];
GO
CREATE PROCEDURE dbo.[IGC_PeriodBuffSelect]
    @Name VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    SELECT BuffIndex, EffectType1, EffectType2, ExpireDate
    FROM dbo.IGC_PeriodBuff
    WHERE Name = @Name;
END
GO

IF OBJECT_ID(N'dbo.IGC_PeriodItemDeleteEx', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_PeriodItemDeleteEx];
GO
CREATE PROCEDURE dbo.[IGC_PeriodItemDeleteEx]
    @UserGuid   INT = 0,
    @Name       VARCHAR(128) = NULL,
    @ItemCode   INT = 0,
    @ItemType   INT = 0,
    @SerialCode BIGINT = 0
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.IGC_PeriodItem
    WHERE UserGUID = @UserGuid AND Name = @Name AND ItemCode = @ItemCode AND ItemType = @ItemType AND SerialCode = @SerialCode;
    SELECT CAST(0 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_PeriodItemExpiredItemSelectEx', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_PeriodItemExpiredItemSelectEx];
GO
CREATE PROCEDURE dbo.[IGC_PeriodItemExpiredItemSelectEx]
    @UserGuid INT = 0,
    @Name     VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @Now BIGINT = DATEDIFF(SECOND, '1970-01-01', GETUTCDATE());
    SELECT ItemCode, SerialCode
    FROM dbo.IGC_PeriodItem
    WHERE UserGUID = @UserGuid AND Name = @Name AND UsedInfo = 1 AND ExpireDateConvert > 0 AND ExpireDateConvert <= @Now;
END
GO

IF OBJECT_ID(N'dbo.IGC_PeriodItemInsertEx', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_PeriodItemInsertEx];
GO
CREATE PROCEDURE dbo.[IGC_PeriodItemInsertEx]
    @UserGuid          INT = 0,
    @Name              VARCHAR(128) = NULL,
    @ItemType          INT = 0,
    @ItemCode          INT = 0,
    @OptionType        INT = 0,
    @EffectType1       INT = 0,
    @EffectType2       INT = 0,
    @SerialCode        BIGINT = 0,
    @Duration          INT = 0,
    @BuyDateConvert    BIGINT = 0,
    @ExpireDateConvert BIGINT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.IGC_PeriodItem WHERE UserGUID = @UserGuid AND Name = @Name AND ItemCode = @ItemCode AND ItemType = @ItemType AND SerialCode = @SerialCode)
    BEGIN
        UPDATE dbo.IGC_PeriodItem
        SET OptionType = ISNULL(@OptionType, 0),
            EffectType1 = ISNULL(@EffectType1, 0),
            EffectType2 = ISNULL(@EffectType2, 0),
            Duration = ISNULL(@Duration, 0),
            BuyDateConvert = ISNULL(@BuyDateConvert, 0),
            ExpireDateConvert = ISNULL(@ExpireDateConvert, 0),
            UsedInfo = 1
        WHERE UserGUID = @UserGuid AND Name = @Name AND ItemCode = @ItemCode AND ItemType = @ItemType AND SerialCode = @SerialCode;
    END
    ELSE
    BEGIN
        INSERT INTO dbo.IGC_PeriodItem (UserGUID, Name, ItemType, ItemCode, OptionType, EffectType1, EffectType2, SerialCode, Duration, BuyDateConvert, ExpireDateConvert, UsedInfo)
        VALUES (ISNULL(@UserGuid, 0), @Name, ISNULL(@ItemType, 0), ISNULL(@ItemCode, 0), ISNULL(@OptionType, 0), ISNULL(@EffectType1, 0), ISNULL(@EffectType2, 0), ISNULL(@SerialCode, 0), ISNULL(@Duration, 0), ISNULL(@BuyDateConvert, 0), ISNULL(@ExpireDateConvert, 0), 1);
    END
    SELECT CAST(0 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.IGC_PeriodItemSelectEx', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_PeriodItemSelectEx];
GO
CREATE PROCEDURE dbo.[IGC_PeriodItemSelectEx]
    @UserGuid INT = 0,
    @Name     VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @Now BIGINT = DATEDIFF(SECOND, '1970-01-01', GETUTCDATE());
    SELECT ItemCode, ItemType, EffectType1, EffectType2, OptionType, SerialCode, BuyDateConvert, ExpireDateConvert
    FROM dbo.IGC_PeriodItem
    WHERE UserGUID = @UserGuid AND Name = @Name AND UsedInfo = 1 AND (ExpireDateConvert = 0 OR ExpireDateConvert > @Now);
END
GO

IF OBJECT_ID(N'dbo.IGC_PersonalStore_AddStore', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_PersonalStore_AddStore];
GO
CREATE PROCEDURE dbo.IGC_PersonalStore_AddStore
    @AccountID VARCHAR(10),
    @Name      VARCHAR(10)
AS
BEGIN
    SET NOCOUNT ON;
    IF NOT EXISTS (SELECT 1 FROM dbo.IGC_PersonalStore_Info WHERE name = @Name)
        INSERT INTO dbo.IGC_PersonalStore_Info (account, name, store_title) VALUES (@AccountID, @Name, '');
    SELECT id, account, name, store_title FROM dbo.IGC_PersonalStore_Info WHERE name = @Name;
END
GO

IF OBJECT_ID(N'dbo.IGC_PlayerTop100_GetClassRanking', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_PlayerTop100_GetClassRanking];
GO
CREATE PROCEDURE dbo.IGC_PlayerTop100_GetClassRanking
    @ClassGroup INT
AS
BEGIN
    SET NOCOUNT ON;
    SELECT TOP 100
        c.Name,
        ISNULL(gm.G_Name, '') AS GuildName,
        c.[Class],
        (c.cLevel + c.mLevel) AS TotalLevel,
        c.RESETS AS Resets,
        c.GrandResets,
        c.MapNumber
    FROM dbo.Character c
    LEFT JOIN dbo.GuildMember gm ON gm.Name = c.Name
    WHERE (c.[Class] & 0xF0) = (@ClassGroup & 0xF0)
    ORDER BY c.GrandResets DESC, c.RESETS DESC, (c.cLevel + c.mLevel) DESC;
END
GO

IF OBJECT_ID(N'dbo.IGC_PlayerTop100_GetRanking', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_PlayerTop100_GetRanking];
GO
CREATE PROCEDURE dbo.IGC_PlayerTop100_GetRanking
AS
BEGIN
    SET NOCOUNT ON;
    SELECT TOP 100
        c.Name,
        ISNULL(gm.G_Name, '') AS GuildName,
        c.[Class],
        (c.cLevel + c.mLevel) AS TotalLevel,
        c.RESETS AS Resets,
        c.GrandResets,
        c.MapNumber
    FROM dbo.Character c
    LEFT JOIN dbo.GuildMember gm ON gm.Name = c.Name
    ORDER BY c.GrandResets DESC, c.RESETS DESC, (c.cLevel + c.mLevel) DESC;
END
GO

IF OBJECT_ID(N'dbo.IGC_SaveExperienceRecoveryPotionData', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_SaveExperienceRecoveryPotionData];
GO
CREATE PROCEDURE dbo.IGC_SaveExperienceRecoveryPotionData
    @Name       VARCHAR(10),
    @Experience BIGINT,
    @DeathTime  BIGINT
AS
BEGIN
    SET NOCOUNT ON;
    INSERT INTO dbo.IGC_ExperienceRecoveryPotion (Name, Experience, DeathTime)
    VALUES (@Name, @Experience, @DeathTime);
END
GO

IF OBJECT_ID(N'dbo.IGC_SetGuildMatchingWaitState', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_SetGuildMatchingWaitState];
GO
CREATE PROCEDURE dbo.[IGC_SetGuildMatchingWaitState]
    @Name  VARCHAR(128) = NULL,
    @State INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    UPDATE dbo.IGC_GuildMatchingWait SET [State] = ISNULL(@State, 0) WHERE ApplicantName = @Name;
    SELECT CAST(0 AS INT) AS [result];
END
GO

IF OBJECT_ID(N'dbo.IGC_SetPartyMemberMuHelperAssist', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_SetPartyMemberMuHelperAssist];
GO
CREATE PROCEDURE dbo.[IGC_SetPartyMemberMuHelperAssist]
    @Name   VARCHAR(128) = NULL,
    @Assist INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    UPDATE dbo.IGC_PartyMember SET IsMuHelperAssist = ISNULL(@Assist, 0) WHERE UserName = @Name;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_StatsSystemLoad', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_StatsSystemLoad];
GO
CREATE PROCEDURE dbo.IGC_StatsSystemLoad
    @Name VARCHAR(10)
AS
BEGIN
    SET NOCOUNT ON;
    SELECT Id, Section, [Count], Awarded FROM dbo.IGC_StatsSystem WHERE Name = @Name;
END
GO

IF OBJECT_ID(N'dbo.IGC_UpdateGuildMatchingMemberCount', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_UpdateGuildMatchingMemberCount];
GO
CREATE PROCEDURE dbo.[IGC_UpdateGuildMatchingMemberCount]
    @GuildName VARCHAR(128) = NULL,
    @Count     INT = 1
AS
BEGIN
    SET NOCOUNT ON;
    UPDATE dbo.IGC_GuildMatching SET GuildMemberCnt = ISNULL(@Count, 1) WHERE GuildName = @GuildName;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_UpdatePartyMatchingEnergyElfStatus', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_UpdatePartyMatchingEnergyElfStatus];
GO
CREATE PROCEDURE dbo.[IGC_UpdatePartyMatchingEnergyElfStatus]
    @LeaderName VARCHAR(128) = NULL,
    @Status     INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    UPDATE dbo.IGC_PartyMatching SET IsEnergyElfInParty = ISNULL(@Status, 0) WHERE PartyLeaderName = @LeaderName;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_UpdatePartyMatchingList', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_UpdatePartyMatchingList];
GO
CREATE PROCEDURE dbo.[IGC_UpdatePartyMatchingList]
    @LeaderName    VARCHAR(128) = NULL,
    @NewLeaderName VARCHAR(128) = NULL,
    @Channel       INT = 0,
    @Level         INT = 1,
    @Class         INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    UPDATE dbo.IGC_PartyMatching
    SET PartyLeaderName = @NewLeaderName,
        Channel = ISNULL(@Channel, 0),
        LeaderLevel = ISNULL(@Level, 1),
        LeaderClass = ISNULL(@Class, 0)
    WHERE PartyLeaderName = @LeaderName;
    UPDATE dbo.IGC_PartyMatchingWait SET LeaderName = @NewLeaderName WHERE LeaderName = @LeaderName;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.IGC_UpdatePartyMatchingMemberCount', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[IGC_UpdatePartyMatchingMemberCount];
GO
CREATE PROCEDURE dbo.[IGC_UpdatePartyMatchingMemberCount]
    @LeaderName VARCHAR(128) = NULL,
    @Count      INT = 1
AS
BEGIN
    SET NOCOUNT ON;
    UPDATE dbo.IGC_PartyMatching SET CurMemberCount = ISNULL(@Count, 1) WHERE PartyLeaderName = @LeaderName;
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.WZ_CS_CheckSiegeGuildList', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_CheckSiegeGuildList];
GO
CREATE PROCEDURE dbo.[WZ_CS_CheckSiegeGuildList]
    @GuildName VARCHAR(128) = NULL
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.MuCastle_SIEGE_GUILDLIST WHERE GUILD_NAME = @GuildName AND GUILD_INVOLVED = 1)
       OR EXISTS (SELECT 1 FROM dbo.MuCastle_DATA WHERE OWNER_GUILD = @GuildName AND CASTLE_OCCUPY = 1)
        SELECT CAST(1 AS INT) AS Result;
    ELSE
        SELECT CAST(0 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.WZ_CS_GetAllGuildMarkRegInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_GetAllGuildMarkRegInfo];
GO
CREATE PROCEDURE dbo.WZ_CS_GetAllGuildMarkRegInfo
    @MapSvrGroup INT
AS
BEGIN
    SET NOCOUNT ON;
    SELECT REG_SIEGE_GUILD, REG_MARKS, CAST(IS_GIVEUP AS INT) AS IS_GIVEUP, SEQ_NUM
    FROM dbo.MuCastle_REG_SIEGE
    WHERE MAP_SVR_GROUP = @MapSvrGroup
    ORDER BY REG_MARKS DESC, SEQ_NUM ASC;
END
GO

IF OBJECT_ID(N'dbo.WZ_CS_GetCalcRegGuildList', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_GetCalcRegGuildList];
GO
CREATE PROCEDURE dbo.[WZ_CS_GetCalcRegGuildList]
    @MapSvrGroup INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    SELECT TOP 100
        r.REG_SIEGE_GUILD,
        r.REG_MARKS,
        ISNULL((SELECT COUNT(1) FROM dbo.GuildMember gm WHERE gm.G_Name = r.REG_SIEGE_GUILD), 0) AS GUILD_MEMBER,
        ISNULL(c.cLevel, 0) AS GM_LEVEL,
        r.SEQ_NUM
    FROM dbo.MuCastle_REG_SIEGE r
    LEFT JOIN dbo.Guild g ON g.G_Name = r.REG_SIEGE_GUILD
    LEFT JOIN dbo.Character c ON c.Name = g.G_Master
    WHERE r.MAP_SVR_GROUP = @MapSvrGroup AND r.IS_GIVEUP = 0
    ORDER BY r.REG_MARKS DESC, r.SEQ_NUM ASC;
END
GO

IF OBJECT_ID(N'dbo.WZ_CS_GetCastleNpcInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_GetCastleNpcInfo];
GO
CREATE PROCEDURE dbo.WZ_CS_GetCastleNpcInfo
    @MapSvrGroup INT
AS
BEGIN
    SET NOCOUNT ON;
    SELECT NPC_NUMBER, NPC_INDEX, NPC_DF_LEVEL, NPC_RG_LEVEL, NPC_MAXHP, NPC_HP, NPC_X, NPC_Y, NPC_DIR
    FROM dbo.MuCastle_NPC
    WHERE MAP_SVR_GROUP = @MapSvrGroup;
END
GO

IF OBJECT_ID(N'dbo.WZ_CS_GetCastleTaxInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_GetCastleTaxInfo];
GO
CREATE PROCEDURE dbo.WZ_CS_GetCastleTaxInfo
    @MapSvrGroup INT
AS
BEGIN
    SET NOCOUNT ON;
    SELECT CAST(MONEY AS BIGINT) AS MONEY, TAX_RATE_CHAOS, TAX_RATE_STORE, TAX_HUNT_ZONE
    FROM dbo.MuCastle_DATA
    WHERE MAP_SVR_GROUP = @MapSvrGroup;
END
GO

IF OBJECT_ID(N'dbo.WZ_CS_GetCastleTotalInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_GetCastleTotalInfo];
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

IF OBJECT_ID(N'dbo.WZ_CS_GetCsGuildUnionInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_GetCsGuildUnionInfo];
GO
CREATE PROCEDURE dbo.WZ_CS_GetCsGuildUnionInfo
    @GuildName VARCHAR(8)
AS
BEGIN
    SET NOCOUNT ON;
    SELECT g2.G_Name AS GUILD_NAME
    FROM dbo.Guild g1
    INNER JOIN dbo.Guild g2 ON (g1.G_Union > 0 AND g2.G_Union = g1.G_Union) OR g2.G_Name = g1.G_Name
    WHERE g1.G_Name = @GuildName;
END
GO

IF OBJECT_ID(N'dbo.WZ_CS_GetGuildMarkRegInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_GetGuildMarkRegInfo];
GO
CREATE PROCEDURE dbo.WZ_CS_GetGuildMarkRegInfo
    @MapSvrGroup INT,
    @GuildName   VARCHAR(8)
AS
BEGIN
    SET NOCOUNT ON;
    SELECT REG_MARKS, SEQ_NUM, CAST(IS_GIVEUP AS INT) AS IS_GIVEUP
    FROM dbo.MuCastle_REG_SIEGE
    WHERE MAP_SVR_GROUP = @MapSvrGroup AND REG_SIEGE_GUILD = @GuildName;
END
GO

IF OBJECT_ID(N'dbo.WZ_CS_GetOwnerGuildMaster', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_GetOwnerGuildMaster];
GO
CREATE PROCEDURE dbo.WZ_CS_GetOwnerGuildMaster
    @MapSvrGroup INT
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (
        SELECT 1
        FROM dbo.MuCastle_DATA d
        INNER JOIN dbo.Guild g ON g.G_Name = d.OWNER_GUILD
        WHERE d.MAP_SVR_GROUP = @MapSvrGroup AND d.CASTLE_OCCUPY = 1
    )
    BEGIN
        SELECT CAST(1 AS INT) AS QueryResult,
               d.OWNER_GUILD AS OwnerGuild,
               g.G_Master AS OwnerGuildMaster
        FROM dbo.MuCastle_DATA d
        INNER JOIN dbo.Guild g ON g.G_Name = d.OWNER_GUILD
        WHERE d.MAP_SVR_GROUP = @MapSvrGroup;
    END
    ELSE
    BEGIN
        SELECT CAST(0 AS INT) AS QueryResult,
               CAST('' AS VARCHAR(8)) AS OwnerGuild,
               CAST('' AS VARCHAR(10)) AS OwnerGuildMaster;
    END
END
GO

IF OBJECT_ID(N'dbo.WZ_CS_GetSiegeGuildInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_GetSiegeGuildInfo];
GO
CREATE PROCEDURE dbo.WZ_CS_GetSiegeGuildInfo
    @MapSvrGroup INT
AS
BEGIN
    SET NOCOUNT ON;
    SELECT GUILD_NAME, GUILD_ID, CAST(GUILD_INVOLVED AS INT) AS GUILD_INVOLVED, GUILD_SCORE
    FROM dbo.MuCastle_SIEGE_GUILDLIST
    WHERE MAP_SVR_GROUP = @MapSvrGroup;
END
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

IF OBJECT_ID(N'dbo.WZ_CS_ReqNpcUpdate', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_ReqNpcUpdate];
GO
CREATE PROCEDURE dbo.WZ_CS_ReqNpcUpdate
    @MapSvrGroup INT, @NpcNumber INT, @NpcIndex INT, @DfLevel INT, @RgLevel INT, @MaxHp INT, @Hp INT, @X INT, @Y INT, @Dir INT
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.MuCastle_NPC WHERE MAP_SVR_GROUP = @MapSvrGroup AND NPC_NUMBER = @NpcNumber AND NPC_INDEX = @NpcIndex)
        UPDATE dbo.MuCastle_NPC SET NPC_DF_LEVEL = @DfLevel, NPC_RG_LEVEL = @RgLevel, NPC_MAXHP = @MaxHp, NPC_HP = @Hp, NPC_X = @X, NPC_Y = @Y, NPC_DIR = @Dir
        WHERE MAP_SVR_GROUP = @MapSvrGroup AND NPC_NUMBER = @NpcNumber AND NPC_INDEX = @NpcIndex;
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

IF OBJECT_ID(N'dbo.WZ_CS_SetSiegeGuildInfo', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CS_SetSiegeGuildInfo];
GO
CREATE PROCEDURE dbo.WZ_CS_SetSiegeGuildInfo
    @MapSvrGroup INT, @GuildName VARCHAR(8), @GuildID INT, @Involved INT, @Score INT
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.MuCastle_SIEGE_GUILDLIST WHERE MAP_SVR_GROUP = @MapSvrGroup AND GUILD_NAME = @GuildName)
        UPDATE dbo.MuCastle_SIEGE_GUILDLIST SET GUILD_ID = @GuildID, GUILD_INVOLVED = @Involved, GUILD_SCORE = @Score
        WHERE MAP_SVR_GROUP = @MapSvrGroup AND GUILD_NAME = @GuildName;
    ELSE
        INSERT INTO dbo.MuCastle_SIEGE_GUILDLIST (MAP_SVR_GROUP, GUILD_NAME, GUILD_ID, GUILD_INVOLVED, GUILD_SCORE)
        VALUES (@MapSvrGroup, @GuildName, @GuildID, @Involved, @Score);
END
GO

IF OBJECT_ID(N'dbo.WZ_CW_InfoLoad', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CW_InfoLoad];
GO
CREATE PROCEDURE dbo.[WZ_CW_InfoLoad]
    @MapSvrGroup INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF NOT EXISTS (SELECT 1 FROM dbo.MuCrywolf_DATA WHERE MAP_SVR_GROUP = @MapSvrGroup)
    BEGIN
        SELECT CAST(0 AS INT) AS [CRYWOLF_OCCUFY], CAST(0 AS INT) AS [CRYWOLF_STATE];
        RETURN;
    END
    SELECT CRYWOLF_OCCUFY, CRYWOLF_STATE
    FROM dbo.MuCrywolf_DATA
    WHERE MAP_SVR_GROUP = @MapSvrGroup;
END
GO

IF OBJECT_ID(N'dbo.WZ_CW_InfoSave', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CW_InfoSave];
GO
CREATE PROCEDURE dbo.[WZ_CW_InfoSave]
    @MapSvrGroup INT = 0,
    @State       INT = 0,
    @Occufy      INT = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.MuCrywolf_DATA WHERE MAP_SVR_GROUP = @MapSvrGroup)
        UPDATE dbo.MuCrywolf_DATA SET CRYWOLF_STATE = ISNULL(@State, 0), CRYWOLF_OCCUFY = ISNULL(@Occufy, 0) WHERE MAP_SVR_GROUP = @MapSvrGroup;
    ELSE
        INSERT INTO dbo.MuCrywolf_DATA (MAP_SVR_GROUP, CRYWOLF_STATE, CRYWOLF_OCCUFY) VALUES (@MapSvrGroup, ISNULL(@State, 0), ISNULL(@Occufy, 0));
    RETURN 0;
END
GO

IF OBJECT_ID(N'dbo.WZ_CreateCharacter', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_CreateCharacter];
GO
CREATE PROCEDURE dbo.WZ_CreateCharacter
    @AccountID VARCHAR(10),
    @Name      VARCHAR(10),
    @Class     INT
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.Character WHERE Name = @Name)
    BEGIN
        SELECT CAST(0 AS INT) AS Result;
        RETURN;
    END

    IF NOT EXISTS (SELECT 1 FROM dbo.DefaultClassType WHERE [Class] = @Class)
    BEGIN
        SELECT CAST(0 AS INT) AS Result;
        RETURN;
    END

    INSERT INTO dbo.Character
    (
        AccountID, Name, cLevel, [Class], LevelUpPoint, Experience,
        Strength, Dexterity, Vitality, Energy, Leadership,
        Life, MaxLife, Mana, MaxMana,
        MapNumber, MapPosX, MapPosY,
        Inventory, MagicList, Quest, MDate, LDate
    )
    SELECT
        @AccountID, @Name, 1, @Class, 0, 0,
        Strength, Dexterity, Vitality, Energy, Leadership,
        Life, MaxLife, Mana, MaxMana,
        MapNumber, MapPosX, MapPosY,
        Inventory, MagicList, Quest, GETDATE(), GETDATE()
    FROM dbo.DefaultClassType
    WHERE [Class] = @Class;

    SELECT CAST(1 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.WZ_DelMail', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_DelMail];
GO
CREATE PROCEDURE dbo.WZ_DelMail
    @Name      VARCHAR(10),
    @MemoIndex INT
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @GUID INT = NULL;
    SELECT @GUID = GUID FROM dbo.T_FriendMain WHERE Name = @Name;
    IF @GUID IS NOT NULL
        DELETE FROM dbo.T_FriendMail WHERE GUID = @GUID AND MemoIndex = @MemoIndex;
    SELECT CAST(1 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.WZ_FriendAdd', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_FriendAdd];
GO
CREATE PROCEDURE dbo.WZ_FriendAdd
    @Name       VARCHAR(10),
    @FriendName VARCHAR(10)
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @G1 INT = NULL, @G2 INT = NULL;
    SELECT @G1 = GUID FROM dbo.T_FriendMain WHERE Name = @Name;
    SELECT @G2 = GUID FROM dbo.T_FriendMain WHERE Name = @FriendName;
    IF @G1 IS NULL OR @G2 IS NULL BEGIN SELECT CAST(0 AS INT) AS Result; RETURN; END
    IF NOT EXISTS (SELECT 1 FROM dbo.T_FriendList WHERE GUID = @G1 AND FriendName = @FriendName)
        INSERT INTO dbo.T_FriendList (GUID, FriendGuid, FriendName, Del) VALUES (@G1, @G2, @FriendName, 0);
    IF NOT EXISTS (SELECT 1 FROM dbo.T_FriendList WHERE GUID = @G2 AND FriendName = @Name)
        INSERT INTO dbo.T_FriendList (GUID, FriendGuid, FriendName, Del) VALUES (@G2, @G1, @Name, 0);
    DELETE FROM dbo.T_WaitFriend WHERE GUID = @G1 AND FriendName = @FriendName;
    SELECT CAST(1 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.WZ_FriendDel', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_FriendDel];
GO
CREATE PROCEDURE dbo.WZ_FriendDel
    @Name       VARCHAR(10),
    @FriendName VARCHAR(10)
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @G1 INT = NULL, @G2 INT = NULL;
    SELECT @G1 = GUID FROM dbo.T_FriendMain WHERE Name = @Name;
    SELECT @G2 = GUID FROM dbo.T_FriendMain WHERE Name = @FriendName;
    IF @G1 IS NOT NULL DELETE FROM dbo.T_FriendList WHERE GUID = @G1 AND FriendName = @FriendName;
    IF @G2 IS NOT NULL DELETE FROM dbo.T_FriendList WHERE GUID = @G2 AND FriendName = @Name;
    SELECT CAST(1 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.WZ_GetItemSerial', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_GetItemSerial];
GO
CREATE PROCEDURE dbo.WZ_GetItemSerial
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @NewSerial BIGINT = 1;
    BEGIN TRANSACTION;
    SELECT @NewSerial = ItemCount FROM dbo.GameServerInfo WITH (UPDLOCK, HOLDLOCK) WHERE Number = 0;
    UPDATE dbo.GameServerInfo SET ItemCount = @NewSerial + 1 WHERE Number = 0;
    COMMIT TRANSACTION;
    /* DataServer reads column index 1 (0-based) */
    SELECT @NewSerial AS ItemCount, @NewSerial AS Serial;
END
GO

IF OBJECT_ID(N'dbo.WZ_GetItemSerial2', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_GetItemSerial2];
GO
CREATE PROCEDURE dbo.WZ_GetItemSerial2
    @Count INT
AS
BEGIN
    SET NOCOUNT ON;
    IF @Count < 1 SET @Count = 1;
    DECLARE @StartSerial BIGINT = 1;
    BEGIN TRANSACTION;
    SELECT @StartSerial = ItemCount FROM dbo.GameServerInfo WITH (UPDLOCK, HOLDLOCK) WHERE Number = 0;
    UPDATE dbo.GameServerInfo SET ItemCount = @StartSerial + @Count WHERE Number = 0;
    COMMIT TRANSACTION;
    SELECT @StartSerial AS ItemCount;
END
GO

IF OBJECT_ID(N'dbo.WZ_GuildCreate', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_GuildCreate];
GO
CREATE PROCEDURE dbo.WZ_GuildCreate
    @GuildName  VARCHAR(8),
    @MasterName VARCHAR(10)
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (SELECT 1 FROM dbo.Guild WHERE G_Name = @GuildName)
    BEGIN
        SELECT CAST(1 AS INT) AS Result;
        RETURN;
    END
    INSERT INTO dbo.Guild (G_Name, G_Mark, G_Score, G_Master, G_Count, G_Notice, G_Type, G_Rival, G_Union, G_Buff)
    VALUES (@GuildName, NULL, 0, @MasterName, 1, '', 0, 0, 0, 0);
    INSERT INTO dbo.GuildMember (Name, G_Name, G_Level, G_Status)
    VALUES (@MasterName, @GuildName, 1, 128);
    SELECT CAST(0 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.WZ_IBS_AddCoin', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_IBS_AddCoin];
GO
CREATE PROCEDURE dbo.WZ_IBS_AddCoin
    @AccountID VARCHAR(10),
    @CoinType  INT,
    @Amount    FLOAT
AS
BEGIN
    SET NOCOUNT ON;
    IF NOT EXISTS (SELECT 1 FROM dbo.T_InGameShop_Point WHERE AccountID = @AccountID)
        INSERT INTO dbo.T_InGameShop_Point (AccountID, WCoin, GoblinPoint) VALUES (@AccountID, 0, 0);
    IF @CoinType = 0
        UPDATE dbo.T_InGameShop_Point SET WCoin = WCoin + CAST(@Amount AS INT) WHERE AccountID = @AccountID;
    ELSE
        UPDATE dbo.T_InGameShop_Point SET GoblinPoint = GoblinPoint + CAST(@Amount AS INT) WHERE AccountID = @AccountID;
END
GO

IF OBJECT_ID(N'dbo.WZ_IBS_AddGift', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_IBS_AddGift];
GO
CREATE PROCEDURE dbo.WZ_IBS_AddGift
    @AccountID VARCHAR(10),
    @UniqueID1 INT,
    @UniqueID2 INT,
    @UniqueID3 INT,
    @AuthCode  INT,
    @GiftFrom  VARCHAR(10),
    @Message   VARCHAR(200),
    @ItemName  VARCHAR(128) = ''
AS
BEGIN
    SET NOCOUNT ON;
    INSERT INTO dbo.T_InGameShop_Items (AuthCode, AccountID, UniqueID1, UniqueID2, UniqueID3, GiftFlag, GiftFrom, GiftMessage, StorageType, UsedItem, ItemName)
    VALUES (@AuthCode, @AccountID, @UniqueID1, @UniqueID2, @UniqueID3, 1, @GiftFrom, @Message, 'G', 0, ISNULL(@ItemName, ''));
    SELECT CAST(1 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.WZ_IBS_AddItem', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_IBS_AddItem];
GO
CREATE PROCEDURE dbo.WZ_IBS_AddItem
    @AccountID VARCHAR(10),
    @UniqueID1 INT,
    @UniqueID2 INT,
    @UniqueID3 INT,
    @AuthCode  INT,
    @ItemName  VARCHAR(128) = ''
AS
BEGIN
    SET NOCOUNT ON;
    INSERT INTO dbo.T_InGameShop_Items (AuthCode, AccountID, UniqueID1, UniqueID2, UniqueID3, GiftFlag, StorageType, UsedItem, ItemName)
    VALUES (@AuthCode, @AccountID, @UniqueID1, @UniqueID2, @UniqueID3, 0, 'S', 0, ISNULL(@ItemName, ''));
    SELECT CAST(1 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.WZ_IBS_DecCoin', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_IBS_DecCoin];
GO
CREATE PROCEDURE dbo.WZ_IBS_DecCoin
    @AccountID VARCHAR(10),
    @CoinType  INT,
    @Amount    FLOAT
AS
BEGIN
    SET NOCOUNT ON;
    IF NOT EXISTS (SELECT 1 FROM dbo.T_InGameShop_Point WHERE AccountID = @AccountID)
        INSERT INTO dbo.T_InGameShop_Point (AccountID, WCoin, GoblinPoint) VALUES (@AccountID, 0, 0);
    IF @CoinType = 0
        UPDATE dbo.T_InGameShop_Point SET WCoin = CASE WHEN WCoin >= CAST(@Amount AS INT) THEN WCoin - CAST(@Amount AS INT) ELSE 0 END WHERE AccountID = @AccountID;
    ELSE
        UPDATE dbo.T_InGameShop_Point SET GoblinPoint = CASE WHEN GoblinPoint >= CAST(@Amount AS INT) THEN GoblinPoint - CAST(@Amount AS INT) ELSE 0 END WHERE AccountID = @AccountID;
END
GO

IF OBJECT_ID(N'dbo.WZ_IBS_DeleteItem', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_IBS_DeleteItem];
GO
CREATE PROCEDURE dbo.WZ_IBS_DeleteItem
    @AccountID  VARCHAR(10),
    @UniqueCode INT,
    @AuthCode   INT
AS
BEGIN
    SET NOCOUNT ON;
    DELETE FROM dbo.T_InGameShop_Items WHERE AccountID = @AccountID AND UniqueCode = @UniqueCode AND AuthCode = @AuthCode;
END
GO

IF OBJECT_ID(N'dbo.WZ_IBS_GetItemToUse', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_IBS_GetItemToUse];
GO
CREATE PROCEDURE dbo.WZ_IBS_GetItemToUse
    @AccountID  VARCHAR(10),
    @UniqueCode INT,
    @AuthCode   INT
AS
BEGIN
    SET NOCOUNT ON;
    IF NOT EXISTS (SELECT 1 FROM dbo.T_InGameShop_Items WHERE AccountID = @AccountID AND UniqueCode = @UniqueCode AND AuthCode = @AuthCode AND UsedItem = 0)
    BEGIN
        SELECT CAST(0 AS INT) AS Result, CAST(0 AS INT) AS UniqueID1, CAST(0 AS INT) AS UniqueID2, CAST(0 AS INT) AS UniqueID3;
        RETURN;
    END
    UPDATE dbo.T_InGameShop_Items SET UsedItem = 1 WHERE AccountID = @AccountID AND UniqueCode = @UniqueCode AND AuthCode = @AuthCode;
    SELECT CAST(1 AS INT) AS Result, UniqueID1, UniqueID2, UniqueID3
    FROM dbo.T_InGameShop_Items
    WHERE AccountID = @AccountID AND UniqueCode = @UniqueCode AND AuthCode = @AuthCode;
END
GO

IF OBJECT_ID(N'dbo.WZ_IBS_GetItemsList', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_IBS_GetItemsList];
GO
CREATE PROCEDURE dbo.WZ_IBS_GetItemsList
    @AccountID VARCHAR(10),
    @Page      INT
AS
BEGIN
    SET NOCOUNT ON;
    SELECT UniqueCode, AuthCode, UniqueID1, UniqueID2, UniqueID3,
           CASE WHEN StorageType = 'G' THEN 1 ELSE 0 END AS InventoryType,
           ISNULL(GiftFrom, '') AS GiftName,
           ISNULL(GiftMessage, '') AS [Message]
    FROM dbo.T_InGameShop_Items
    WHERE AccountID = @AccountID AND UsedItem = 0
    ORDER BY UniqueCode DESC;
END
GO

IF OBJECT_ID(N'dbo.WZ_IBS_GetItemsListSearch', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_IBS_GetItemsListSearch];
GO
CREATE PROCEDURE dbo.WZ_IBS_GetItemsListSearch
    @AccountID     VARCHAR(10),
    @InventoryType INT = 0,
    @Search        VARCHAR(128) = ''
AS
BEGIN
    SET NOCOUNT ON;
    SELECT UniqueCode, AuthCode, UniqueID1, UniqueID2, UniqueID3,
           CASE WHEN StorageType = 'G' THEN 1 ELSE 0 END AS InventoryType,
           ISNULL(GiftFrom, '') AS GiftName,
           ISNULL(GiftMessage, '') AS [Message]
    FROM dbo.T_InGameShop_Items
    WHERE AccountID = @AccountID
      AND UsedItem = 0
      AND (ISNULL(@InventoryType, 0) = 0 OR (@InventoryType = 1 AND StorageType = 'S') OR (@InventoryType = 2 AND StorageType = 'G'))
      AND (ISNULL(@Search, '') = '' OR ItemName LIKE '%' + @Search + '%')
    ORDER BY UniqueCode DESC;
END
GO

IF OBJECT_ID(N'dbo.WZ_UserGuidCreate', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_UserGuidCreate];
GO
CREATE PROCEDURE dbo.WZ_UserGuidCreate
    @Name VARCHAR(10)
AS
BEGIN
    SET NOCOUNT ON;
    IF NOT EXISTS (SELECT 1 FROM dbo.T_FriendMain WHERE Name = @Name)
        INSERT INTO dbo.T_FriendMain (Name, MemoCount, MemoTotal) VALUES (@Name, 0, 0);
    SELECT GUID FROM dbo.T_FriendMain WHERE Name = @Name;
END
GO

IF OBJECT_ID(N'dbo.WZ_WaitFriendAdd', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_WaitFriendAdd];
GO
CREATE PROCEDURE dbo.WZ_WaitFriendAdd
    @Name       VARCHAR(10),
    @FriendName VARCHAR(10),
    @Flag       INT
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @G1 INT = NULL, @G2 INT = NULL;
    SELECT @G1 = GUID FROM dbo.T_FriendMain WHERE Name = @Name;
    SELECT @G2 = GUID FROM dbo.T_FriendMain WHERE Name = @FriendName;
    IF @G1 IS NULL OR @G2 IS NULL BEGIN SELECT CAST(0 AS INT) AS Result; RETURN; END
    IF NOT EXISTS (SELECT 1 FROM dbo.T_WaitFriend WHERE GUID = @G2 AND FriendName = @Name)
        INSERT INTO dbo.T_WaitFriend (GUID, FriendGuid, FriendName) VALUES (@G2, @G1, @Name);
    SELECT CAST(1 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.WZ_WaitFriendDel', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_WaitFriendDel];
GO
CREATE PROCEDURE dbo.WZ_WaitFriendDel
    @Name       VARCHAR(10),
    @FriendName VARCHAR(10)
AS
BEGIN
    SET NOCOUNT ON;
    DECLARE @G1 INT = NULL;
    SELECT @G1 = GUID FROM dbo.T_FriendMain WHERE Name = @Name;
    IF @G1 IS NOT NULL DELETE FROM dbo.T_WaitFriend WHERE GUID = @G1 AND FriendName = @FriendName;
    SELECT CAST(1 AS INT) AS Result;
END
GO

IF OBJECT_ID(N'dbo.WZ_WriteMail', N'P') IS NOT NULL
    DROP PROCEDURE dbo.[WZ_WriteMail];
GO
CREATE PROCEDURE dbo.WZ_WriteMail
    @Sender  VARCHAR(10),
    @Target  VARCHAR(10),
    @Subject VARCHAR(50),
    @Dir     INT,
    @Act     INT,
    @Flag    INT
AS
BEGIN
    SET NOCOUNT ON;

    DECLARE @GUID INT = NULL;
    SELECT @GUID = GUID FROM dbo.T_FriendMain WHERE Name = @Target;

    IF @GUID IS NULL
    BEGIN
        IF EXISTS (SELECT 1 FROM dbo.Character WHERE Name = @Target)
        BEGIN
            INSERT INTO dbo.T_FriendMain (Name, MemoCount, MemoTotal) VALUES (@Target, 0, 0);
            SET @GUID = SCOPE_IDENTITY();
        END
        ELSE
        BEGIN
            SELECT CAST(5 AS INT) AS MemoIndex, CAST(-1 AS INT) AS GUID;
            RETURN;
        END
    END

    IF (SELECT COUNT(1) FROM dbo.T_FriendMail WHERE GUID = @GUID) >= 50
    BEGIN
        SELECT CAST(6 AS INT) AS MemoIndex, CAST(-1 AS INT) AS GUID;
        RETURN;
    END

    INSERT INTO dbo.T_FriendMail (GUID, FriendName, Subject, bRead, Dir, Act)
    VALUES (@GUID, @Sender, @Subject, 0, @Dir, @Act);

    DECLARE @MemoIndex INT = SCOPE_IDENTITY();
    IF @MemoIndex <= 10
        SET @MemoIndex = @MemoIndex; -- table seeded at IDENTITY(11,1)

    UPDATE dbo.T_FriendMain
    SET MemoCount = MemoCount + 1,
        MemoTotal = MemoTotal + 1
    WHERE GUID = @GUID;

    SELECT CAST(@MemoIndex AS INT) AS MemoIndex, @GUID AS GUID;
END
GO
