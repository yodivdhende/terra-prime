/**
 * Characters, their versions and version contents, per-character access grants, and parties.
 *
 * Part of the schema described in `./index.ts` — see that file for the naming and
 * constraint-pinning rules that apply to every table here.
 */
import {
	foreignKey,
	index,
	int,
	mysqlEnum,
	mysqlTable,
	primaryKey,
	varchar
} from 'drizzle-orm/mysql-core';
import { characterKind } from './enums';
import { users } from './auth';
import { expertise, implants, items } from './catalog';
import { companies } from './companies';

export const characters = mysqlTable(
	'Characters',
	{
		id: int('Id').autoincrement().primaryKey(),
		name: varchar('Name', { length: 254 }),
		owner: int('Owner'),
		backstoryId: varchar('BackstoryId', { length: 128 }),
		implantLimit: int('ImplantLimit').notNull().default(2),
		// `npc` rows are authored by an admin and handed to an event's extras; everything below
		// `Characters` — versions and their contents — is shared with player characters.
		kind: mysqlEnum('Kind', characterKind).notNull().default('player')
	},
	(table) => [
		index('Owner').on(table.owner),
		foreignKey({
			name: 'Characters_ibfk_1',
			columns: [table.owner],
			foreignColumns: [users.id]
		})
	]
);

export const characterVersions = mysqlTable(
	'Character_Versions',
	{
		id: int('Id').autoincrement().primaryKey(),
		characterId: int('Character').notNull(),
		name: varchar('Name', { length: 254 }),
		companyId: int('Company').notNull()
	},
	(table) => [
		index('Character').on(table.characterId),
		index('cv_company_key').on(table.companyId),
		foreignKey({
			name: 'Character_Versions_Characters',
			columns: [table.characterId],
			foreignColumns: [characters.id]
		}),
		foreignKey({
			name: 'cv_company',
			columns: [table.companyId],
			foreignColumns: [companies.id]
		})
	]
);

export const characterVersionExpertise = mysqlTable(
	'Character_Version_Expertise',
	{
		id: int('Id').autoincrement().primaryKey(),
		characterVersionId: int('CharacterVersion'),
		expertiseId: int('Expertise'),
		value: int('Value')
	},
	(table) => [
		index('CharacterVersion').on(table.characterVersionId),
		// Named `Skill` because 0013_rename_skills_to_expertise renamed the column but not the index.
		index('Skill').on(table.expertiseId),
		foreignKey({
			name: 'Character_Version_Expertise_ibfk_1',
			columns: [table.characterVersionId],
			foreignColumns: [characterVersions.id]
		})
	]
);

export const characterVersionImplants = mysqlTable(
	'Character_Version_Implants',
	{
		id: int('Id').autoincrement().primaryKey(),
		characterVersionId: int('CharacterVersion'),
		implantId: int('Implant'),
		slot: int('Slot').notNull().default(1),
		/**
		 * What is left of this fitted implant's charges. Counted down by the player activating it
		 * and only ever put back by an admin — see `Implants.MaxCharges` for the ceiling, and
		 * `character_version.repo.ts` for the two mutations that move it.
		 */
		chargesRemaining: int('ChargesRemaining').notNull().default(0)
	},
	(table) => [
		index('CharacterVersion').on(table.characterVersionId),
		index('Implant').on(table.implantId),
		foreignKey({
			name: 'Character_Version_Implants_ibfk_1',
			columns: [table.characterVersionId],
			foreignColumns: [characterVersions.id]
		}),
		foreignKey({
			name: 'Character_Version_Implants_ibfk_2',
			columns: [table.implantId],
			foreignColumns: [implants.id]
		})
	]
);

export const characterVersionItems = mysqlTable(
	'Character_Version_Items',
	{
		id: int('Id').autoincrement().primaryKey(),
		characterVersionId: int('CharacterVersion'),
		itemId: int('Item'),
		count: int('Count').default(1)
	},
	(table) => [
		index('CharacterVersion').on(table.characterVersionId),
		index('Item').on(table.itemId),
		foreignKey({
			name: 'Character_Version_Items_ibfk_1',
			columns: [table.characterVersionId],
			foreignColumns: [characterVersions.id]
		}),
		foreignKey({
			name: 'Character_Version_Items_ibfk_2',
			columns: [table.itemId],
			foreignColumns: [items.id]
		})
	]
);

export const itemCharacterAccess = mysqlTable(
	'Item_Character_Access',
	{
		itemId: int('ItemId').notNull(),
		characterId: int('CharacterId').notNull()
	},
	(table) => [
		primaryKey({ columns: [table.itemId, table.characterId] }),
		foreignKey({ name: 'ica_item', columns: [table.itemId], foreignColumns: [items.id] }),
		foreignKey({
			name: 'ica_character',
			columns: [table.characterId],
			foreignColumns: [characters.id]
		})
	]
);

export const implantCharacterAccess = mysqlTable(
	'Implant_Character_Access',
	{
		implantId: int('ImplantId').notNull(),
		characterId: int('CharacterId').notNull()
	},
	(table) => [
		primaryKey({ columns: [table.implantId, table.characterId] }),
		foreignKey({ name: 'imca_implant', columns: [table.implantId], foreignColumns: [implants.id] }),
		foreignKey({
			name: 'imca_character',
			columns: [table.characterId],
			foreignColumns: [characters.id]
		})
	]
);

export const expertiseCharacterAccess = mysqlTable(
	'Expertise_Character_Access',
	{
		expertiseId: int('ExpertiseId').notNull(),
		characterId: int('CharacterId').notNull()
	},
	(table) => [
		primaryKey({ columns: [table.expertiseId, table.characterId] }),
		foreignKey({
			name: 'eca_expertise',
			columns: [table.expertiseId],
			foreignColumns: [expertise.id]
		}),
		foreignKey({
			name: 'eca_character',
			columns: [table.characterId],
			foreignColumns: [characters.id]
		})
	]
);

export const party = mysqlTable('Party', {
	id: int('Id').autoincrement().primaryKey(),
	name: varchar('Name', { length: 254 })
});

export const partyMembers = mysqlTable(
	'Party_Members',
	{
		partyId: int('Party').notNull(),
		memberId: int('Member').notNull()
	},
	(table) => [
		primaryKey({ columns: [table.partyId, table.memberId] }),
		index('Member').on(table.memberId),
		foreignKey({
			name: 'Party_Members_ibfk_1',
			columns: [table.partyId],
			foreignColumns: [party.id]
		}),
		foreignKey({
			name: 'Party_Members_ibfk_2',
			columns: [table.memberId],
			foreignColumns: [characters.id]
		})
	]
);
