import { isNumberOrError } from '$lib/request.utils';
import { createEventCards } from '$lib/server/device-card.service';
import { BadRequest } from '$lib/types/errors';
import { UserRole } from '$lib/types/roles';
import { getSessionToken } from '$lib/utils/cookies';
import { authGuard, handleRequest } from '$lib/utils/request';
import { json, type RequestHandler } from '@sveltejs/kit';

/**
 * The SD card contents for an event's players. `{}` is everyone, `{ userIds }` is a selection — one
 * player's spare, say. POST because it creates cards and re-binds them to this event's character.
 *
 * The answer holds WiFi and broker passwords, so it must not be kept by anything along the way.
 */
export const POST: RequestHandler = async ({ cookies, params, request }) => {
	return handleRequest(async () => {
		await authGuard(getSessionToken(cookies), [UserRole.admin]);
		const eventId = isNumberOrError(params.eventId);
		const body: unknown = await request.json();
		if (typeof body !== 'object' || body === null) throw new BadRequest();
		const { userIds } = body as { userIds?: unknown };
		if (userIds !== undefined && isIdList(userIds) === false) {
			throw new BadRequest('userIds must be a list of user ids');
		}
		return json(await createEventCards(eventId, userIds), {
			headers: { 'cache-control': 'no-store' }
		});
	});
};

function isIdList(value: unknown): value is number[] {
	return Array.isArray(value) && value.every((id) => Number.isInteger(id));
}
