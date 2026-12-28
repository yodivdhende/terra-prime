import { syncBrokerLogins } from '$lib/server/device-card.service';
import { UserRole } from '$lib/types/roles';
import { getSessionToken } from '$lib/utils/cookies';
import { authGuard, handleRequest } from '$lib/utils/request';
import { json, type RequestHandler } from '@sveltejs/kit';

/** Repairs the broker's device logins from the registry, after a reset or a missed update. */
export const POST: RequestHandler = async ({ cookies }) => {
	return handleRequest(async () => {
		await authGuard(getSessionToken(cookies), [UserRole.admin]);
		return json(await syncBrokerLogins());
	});
};
