import { isNumberOrError } from '$lib/request.utils';
import { createDeviceCard } from '$lib/server/device-card.service';
import { UserRole } from '$lib/types/roles';
import { getSessionToken } from '$lib/utils/cookies';
import { authGuard, handleRequest } from '$lib/utils/request';
import { json, type RequestHandler } from '@sveltejs/kit';

/**
 * The SD card config for one AguesGuard, as it is registered now. POST because it makes sure the
 * broker knows the device's login.
 *
 * The answer holds WiFi and broker passwords, so it must not be kept by anything along the way.
 */
export const POST: RequestHandler = async ({ cookies, params }) => {
	return handleRequest(async () => {
		await authGuard(getSessionToken(cookies), [UserRole.admin]);
		const deviceId = isNumberOrError(params.id);
		return json(await createDeviceCard(deviceId), {
			headers: { 'cache-control': 'no-store' }
		});
	});
};
