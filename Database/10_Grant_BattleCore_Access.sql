/* ===========================================================================
   10 - Access of the DataServer login to BattleCore
   Run in: BattleCore, by a sysadmin or the database owner:
     sqlcmd -S localhost -E -d BattleCore -b -v LoginName="mu_s22" -i 10_Grant_BattleCore_Access.sql
   The IGC_BattleCore_* procedures of MuOnline read and write tables of BattleCore,
   so the login needs data access and EXECUTE there. No schema rights are given.
   =========================================================================== */
SET NOCOUNT ON;
SET XACT_ABORT ON;
GO

IF DATABASE_PRINCIPAL_ID(N'$(LoginName)') IS NULL
    CREATE USER [$(LoginName)] FOR LOGIN [$(LoginName)];
GO
ALTER ROLE db_datareader ADD MEMBER [$(LoginName)];
ALTER ROLE db_datawriter ADD MEMBER [$(LoginName)];
GRANT EXECUTE TO [$(LoginName)];
GO
