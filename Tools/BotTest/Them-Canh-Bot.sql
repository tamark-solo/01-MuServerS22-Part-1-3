-- Wings for the bot characters made before the starter gift had them: the small first wings of the class at +7 as in StarterInventory.xml,
-- here without an end date. Only an empty wing slot (7) of a bot whose account is offline is written; nothing else changes.
--   sqlcmd -S <server> -E -b -I -d <CharacterDB> -i Them-Canh-Bot.sql
SET NOCOUNT ON; SET XACT_ABORT ON;

DECLARE @Wing TABLE (Class int PRIMARY KEY, Item int, Opt varbinary(1));
INSERT @Wing VALUES (0, 12*512+133, 0x3B), (1, 12*512+134, 0x3B), (2, 12*512+132, 0x3B), (3, 12*512+134, 0x3B), (4, 12*512+130, 0x3B), (5, 12*512+131, 0x3B),
	(6, 12*512+135, 0x38), (7, 12*512+278, 0x38), (8, 12*512+133, 0x3B), (9, 12*512+134, 0x3B), (10, 12*512+133, 0x3B), (11, 12*512+154, 0x38),
	(12, 12*512+133, 0x3B), (13, 12*512+172, 0x38), (14, 12*512+133, 0x3B), (15, 21*512, 0x3F);	-- level 7, option 3; luck only on the Cloak of Protection

BEGIN TRANSACTION;

DECLARE @Bot TABLE (Name varchar(10) COLLATE DATABASE_DEFAULT PRIMARY KEY, Item int, Opt varbinary(1), Row int, Size int);
INSERT @Bot
SELECT c.Name, w.Item, w.Opt, ROW_NUMBER() OVER (ORDER BY c.Name) - 1, DATALENGTH(c.Inventory)
FROM dbo.Character c WITH (UPDLOCK, HOLDLOCK)
JOIN @Wing w ON w.Class = c.Class / 16
WHERE c.AccountID LIKE 'bottest[0-9][0-9]' AND c.Name LIKE 'Bot%' AND c.Name NOT LIKE 'BotMo%'
	AND DATALENGTH(c.Inventory) > 12 * 32 AND SUBSTRING(c.Inventory, 7 * 32 + 1, 32) = CONVERT(varbinary(32), REPLICATE(CHAR(255), 32))
	AND NOT EXISTS (SELECT 1 FROM dbo.MEMB_STAT s WHERE s.memb___id = c.AccountID COLLATE DATABASE_DEFAULT AND s.ConnectStat <> 0);

DECLARE @Count int = (SELECT COUNT(*) FROM @Bot), @Serial bigint;
IF @Count = 0 BEGIN ROLLBACK; PRINT 'no bot without wings'; RETURN; END

DECLARE @Reserved TABLE (Serial bigint);
INSERT @Reserved EXEC dbo.WZ_GetItemSerial2 @Count;
SELECT @Serial = Serial FROM @Reserved;
IF @Serial IS NULL OR @Serial < 1 BEGIN ROLLBACK; RAISERROR('no serials', 16, 1); RETURN; END

-- 32 bytes of ItemByteConvert32: type, level and options, durability 210, serial high, type bit 8, set, type bits 9..13, harmony, 5 sockets, serial low, 12 free
UPDATE c SET Inventory = SUBSTRING(c.Inventory, 1, 7 * 32)
	+ CONVERT(binary(1), b.Item % 256) + b.Opt + 0xD2 + CONVERT(binary(4), CONVERT(int, (@Serial + b.Row) / 4294967296))
	+ CONVERT(binary(1), (b.Item & 256) / 2) + 0x00 + CONVERT(binary(1), (b.Item & 7680) / 32 | (b.Item / 8192 & 1)) + 0x00 + 0xFFFFFFFFFF
	+ SUBSTRING(CONVERT(binary(8), @Serial + b.Row), 5, 4) + 0xFFFFFFFFFFFFFFFFFFFFFFFF
	+ SUBSTRING(c.Inventory, 8 * 32 + 1, b.Size - 8 * 32)
FROM dbo.Character c JOIN @Bot b ON b.Name = c.Name COLLATE DATABASE_DEFAULT;

IF @@ROWCOUNT <> @Count OR EXISTS (SELECT 1 FROM dbo.Character c JOIN @Bot b ON b.Name = c.Name COLLATE DATABASE_DEFAULT WHERE DATALENGTH(c.Inventory) <> b.Size)
BEGIN ROLLBACK; RAISERROR('inventory size changed, nothing written', 16, 1); RETURN; END

COMMIT;
SELECT c.Name, c.cLevel, CONVERT(varchar(64), SUBSTRING(c.Inventory, 7 * 32 + 1, 32), 2) AS Wing FROM dbo.Character c JOIN @Bot b ON b.Name = c.Name COLLATE DATABASE_DEFAULT ORDER BY c.Name;
