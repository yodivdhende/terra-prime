ALTER TABLE `Device_AguesGuard` ADD `Player` int;--> statement-breakpoint
ALTER TABLE `Device_AguesGuard` ADD CONSTRAINT `dagd_player` UNIQUE(`Player`);--> statement-breakpoint
ALTER TABLE `Device_AguesGuard` ADD CONSTRAINT `dagd_player_user` FOREIGN KEY (`Player`) REFERENCES `Users`(`Id`) ON DELETE set null ON UPDATE no action;