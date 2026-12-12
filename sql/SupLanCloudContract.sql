-- Test-only Cloud snapshot with SERVER binding projection (protocol 30).
-- Schema: Version20261207154421.php plus SupLanPeerState.canonicalBindings. SQL objects: migrations/mariadb/{procedures,views}/.
-- Load after the standard Core test database. Use Cloud migrations for deployments.

CREATE TABLE supla_suplan_acl (id INT AUTO_INCREMENT NOT NULL, user_id INT NOT NULL, source_device_id INT NOT NULL, source_channel_id INT NOT NULL, destination_device_id INT NOT NULL, configuration_channel_id INT DEFAULT NULL, binding_target_channel_id INT DEFAULT NULL, origin TINYINT UNSIGNED NOT NULL COMMENT '(DC2Type:tinyint)', configuration_key VARCHAR(64) DEFAULT NULL, permissions TINYINT UNSIGNED NOT NULL COMMENT '(DC2Type:tinyint)', status TINYINT UNSIGNED NOT NULL COMMENT '(DC2Type:tinyint)', peer_requested TINYINT(1) DEFAULT NULL, source_type INT NOT NULL, source_function INT NOT NULL, revision INT UNSIGNED DEFAULT 1 NOT NULL, created_at DATETIME NOT NULL COMMENT '(DC2Type:utcdatetime)', decided_at DATETIME DEFAULT NULL COMMENT '(DC2Type:utcdatetime)', open_request TINYINT(1) DEFAULT NULL, INDEX IDX_7B5040DBA76ED395 (user_id), INDEX IDX_7B5040DBFC3A541A (source_device_id), INDEX IDX_7B5040DBE41D08E (source_channel_id), INDEX IDX_7B5040DBC524772E (destination_device_id), INDEX IDX_7B5040DB8EC62DFA (configuration_channel_id), INDEX IDX_7B5040DB284CEE0B (binding_target_channel_id), INDEX suplan_acl_destination (user_id, destination_device_id, status, id), INDEX suplan_acl_resource (user_id, source_channel_id, status), INDEX suplan_acl_source (user_id, source_device_id, destination_device_id), UNIQUE INDEX suplan_acl_configuration (configuration_channel_id, configuration_key), UNIQUE INDEX suplan_acl_open_request (user_id, destination_device_id, source_channel_id, open_request), PRIMARY KEY(id)) DEFAULT CHARACTER SET utf8 COLLATE `utf8_unicode_ci` ENGINE = InnoDB;
CREATE TABLE supla_suplan_peer_state (id INT AUTO_INCREMENT NOT NULL, user_id INT NOT NULL, source_device_id INT NOT NULL, destination_device_id INT NOT NULL, lifecycle TINYINT UNSIGNED DEFAULT 3 NOT NULL COMMENT '(DC2Type:tinyint)', peer_generation INT UNSIGNED DEFAULT 1 NOT NULL, acl_revision INT UNSIGNED DEFAULT 1 NOT NULL, change_revision BIGINT UNSIGNED DEFAULT 0 NOT NULL, provisioned_root_epoch INT UNSIGNED DEFAULT 0 NOT NULL, provisioned_peer_generation INT UNSIGNED DEFAULT 0 NOT NULL, canonical_acl VARBINARY(534) NOT NULL, canonical_bindings VARBINARY(560) DEFAULT NULL, source_empty_acked TINYINT(1) DEFAULT 0 NOT NULL, destination_empty_acked TINYINT(1) DEFAULT 0 NOT NULL, source_removed TINYINT(1) DEFAULT 0 NOT NULL, destination_removed TINYINT(1) DEFAULT 0 NOT NULL, dirty TINYINT(1) DEFAULT 0 NOT NULL, INDEX IDX_F87ABC4AA76ED395 (user_id), INDEX suplan_peer_dirty (user_id, dirty, id), INDEX suplan_peer_source (user_id, source_device_id, lifecycle), INDEX suplan_peer_destination (user_id, destination_device_id, lifecycle), UNIQUE INDEX suplan_peer_pair (source_device_id, destination_device_id), PRIMARY KEY(id)) DEFAULT CHARACTER SET utf8 COLLATE `utf8_unicode_ci` ENGINE = InnoDB;
ALTER TABLE supla_suplan_acl ADD CONSTRAINT FK_7B5040DBA76ED395 FOREIGN KEY (user_id) REFERENCES supla_user (id) ON DELETE CASCADE;
ALTER TABLE supla_suplan_acl ADD CONSTRAINT FK_7B5040DBFC3A541A FOREIGN KEY (source_device_id) REFERENCES supla_iodevice (id) ON DELETE CASCADE;
ALTER TABLE supla_suplan_acl ADD CONSTRAINT FK_7B5040DBE41D08E FOREIGN KEY (source_channel_id) REFERENCES supla_dev_channel (id) ON DELETE CASCADE;
ALTER TABLE supla_suplan_acl ADD CONSTRAINT FK_7B5040DBC524772E FOREIGN KEY (destination_device_id) REFERENCES supla_iodevice (id) ON DELETE CASCADE;
ALTER TABLE supla_suplan_acl ADD CONSTRAINT FK_7B5040DB8EC62DFA FOREIGN KEY (configuration_channel_id) REFERENCES supla_dev_channel (id) ON DELETE CASCADE;
ALTER TABLE supla_suplan_acl ADD CONSTRAINT FK_7B5040DB284CEE0B FOREIGN KEY (binding_target_channel_id) REFERENCES supla_dev_channel (id) ON DELETE CASCADE;
ALTER TABLE supla_suplan_peer_state ADD CONSTRAINT FK_F87ABC4AA76ED395 FOREIGN KEY (user_id) REFERENCES supla_user (id) ON DELETE CASCADE;
ALTER TABLE supla_iodevice ADD suplan_root_epoch INT UNSIGNED DEFAULT NULL, ADD suplan_accepted_channels VARBINARY(512) DEFAULT NULL;

-- One row per valid accepted contribution. Transport eligibility is checked by the caller.
-- Core consumers should receive SELECT only, never DML privileges on this view.
CREATE OR REPLACE ALGORITHM = MERGE SQL SECURITY DEFINER VIEW `supla_v_suplan_valid_acl` AS
SELECT a.id, a.user_id, a.source_device_id, a.destination_device_id, a.source_channel_id,
       a.permissions, a.origin, a.configuration_channel_id, a.configuration_key, a.binding_target_channel_id
FROM supla_suplan_acl a
JOIN supla_dev_channel c ON c.id = a.source_channel_id AND c.user_id = a.user_id
    AND c.iodevice_id = a.source_device_id AND c.type = a.source_type
    AND c.func = a.source_function AND c.func <> 0
JOIN supla_iodevice s ON s.id = a.source_device_id AND s.user_id = a.user_id
JOIN supla_iodevice d ON d.id = a.destination_device_id AND d.user_id = a.user_id
LEFT JOIN supla_dev_channel b ON b.id = a.binding_target_channel_id
    AND b.user_id = a.user_id AND b.iodevice_id = a.destination_device_id
LEFT JOIN supla_dev_channel cfg ON cfg.id = a.configuration_channel_id AND cfg.user_id = a.user_id
WHERE a.status = 2 AND a.permissions BETWEEN 1 AND 7
    AND ((a.origin = 2 AND a.configuration_channel_id IS NULL AND a.configuration_key IS NULL
            AND a.binding_target_channel_id IS NULL)
        OR (a.origin = 1 AND a.permissions = 1 AND a.configuration_key IS NOT NULL
            AND ((a.binding_target_channel_id IS NULL AND cfg.iodevice_id = a.destination_device_id)
              OR (a.binding_target_channel_id IS NOT NULL AND cfg.id = a.source_channel_id))))
    AND (a.binding_target_channel_id IS NULL OR
        (b.type = 2900 AND ((a.configuration_key = 'pumpSwitchChannelId' AND b.func = 960)
            OR (a.configuration_key = 'heatOrColdSourceSwitchChannelId' AND b.func = 970))))
    AND ((a.permissions & 4) = 0 OR (c.type = 11000 AND c.func = 700
        AND COALESCE(JSON_LENGTH(JSON_EXTRACT(c.properties, '$.actionTriggerCapabilities')), 0) > 0));

DELIMITER $$
DROP PROCEDURE IF EXISTS `supla_resource_access_pending`$$
CREATE PROCEDURE `supla_resource_access_pending`(
    IN p_user INT, IN p_destination INT, IN p_channel INT,
    IN p_permissions INT, IN p_mode INT, IN p_allow BOOLEAN
)
    NOT DETERMINISTIC MODIFIES SQL DATA SQL SECURITY DEFINER
proc: BEGIN
    DECLARE v_done BOOLEAN DEFAULT FALSE;
    DECLARE v_lock INT DEFAULT NULL;
    DECLARE v_source INT DEFAULT NULL;
    DECLARE v_type INT;
    DECLARE v_function INT;
    DECLARE v_source_virtual BOOLEAN;
    DECLARE v_device_virtual BOOLEAN;
    DECLARE v_flags INT;
    DECLARE v_root BIGINT UNSIGNED;
    DECLARE v_channels VARBINARY(512);
    DECLARE v_actions INT;
    DECLARE v_offset INT DEFAULT 1;
    DECLARE v_found BOOLEAN DEFAULT FALSE;
    DECLARE v_entry INT DEFAULT NULL;
    DECLARE v_status INT;
    DECLARE v_old_permissions INT;
    DECLARE v_peer BOOLEAN;
    DECLARE v_old_source INT;
    DECLARE v_old_type INT;
    DECLARE v_old_function INT;
    DECLARE v_grant INT;
    DECLARE v_coverage INT DEFAULT 0;
    DECLARE v_missing INT;
    DECLARE accepted CURSOR FOR
        SELECT a.permissions FROM supla_suplan_acl a
        JOIN supla_dev_channel c ON c.id = a.source_channel_id AND c.user_id = a.user_id
            AND c.iodevice_id = a.source_device_id AND c.type = a.source_type AND c.func = a.source_function AND c.func <> 0
        LEFT JOIN supla_dev_channel b ON b.id = a.binding_target_channel_id
            AND b.user_id = a.user_id AND b.iodevice_id = a.destination_device_id
        LEFT JOIN supla_dev_channel cfg ON cfg.id = a.configuration_channel_id AND cfg.user_id = a.user_id
        WHERE a.user_id = p_user AND a.destination_device_id = p_destination
          AND a.source_channel_id = p_channel AND a.source_device_id = v_source AND a.status = 2
          AND a.permissions BETWEEN 1 AND 7
          AND ((a.origin = 2 AND a.configuration_channel_id IS NULL AND a.configuration_key IS NULL
                  AND a.binding_target_channel_id IS NULL)
              OR (a.origin = 1 AND a.permissions = 1 AND a.configuration_key IS NOT NULL
                  AND ((a.binding_target_channel_id IS NULL AND cfg.iodevice_id = a.destination_device_id)
                    OR (a.binding_target_channel_id IS NOT NULL AND cfg.id = a.source_channel_id))))
          AND ((a.permissions & 4) = 0 OR (c.type = 11000 AND c.func = 700
              AND COALESCE(JSON_LENGTH(JSON_EXTRACT(c.properties, '$.actionTriggerCapabilities')), 0) > 0))
          AND (a.binding_target_channel_id IS NULL OR (b.type = 2900
            AND ((a.configuration_key = 'pumpSwitchChannelId' AND b.func = 960)
              OR (a.configuration_key = 'heatOrColdSourceSwitchChannelId' AND b.func = 970))))
        ORDER BY a.id FOR UPDATE;
    DECLARE CONTINUE HANDLER FOR NOT FOUND SET v_done = TRUE;
    IF @@in_transaction = 0 OR p_permissions IS NULL OR p_permissions NOT BETWEEN 1 AND 7
        OR p_mode IS NULL OR p_mode NOT IN (1, 2) OR (p_mode = 2 AND p_permissions <> 1)
        OR p_allow IS NULL OR p_allow NOT IN (0, 1) THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Invalid SupLAN demand';
    END IF;
    SELECT id INTO v_lock FROM supla_user WHERE id = p_user FOR UPDATE;
    IF v_lock IS NULL THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Unknown SupLAN account'; END IF;
    SET v_lock = NULL;
    SELECT id INTO v_lock FROM supla_iodevice WHERE id = p_destination AND user_id = p_user
        AND is_virtual = 0 AND (flags & 524288) <> 0 FOR UPDATE;
    IF v_lock IS NULL THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Invalid SupLAN destination'; END IF;
    SET v_done = FALSE;
    SELECT c.iodevice_id, c.type, c.func, c.is_virtual, s.is_virtual, s.flags,
        s.suplan_root_epoch, s.suplan_accepted_channels,
        COALESCE(JSON_LENGTH(JSON_EXTRACT(c.properties, '$.actionTriggerCapabilities')), 0)
        INTO v_source, v_type, v_function, v_source_virtual, v_device_virtual, v_flags, v_root, v_channels, v_actions
        FROM supla_dev_channel c JOIN supla_iodevice s ON s.id = c.iodevice_id AND s.user_id = c.user_id
        WHERE c.id = p_channel AND c.user_id = p_user AND c.func <> 0 AND c.iodevice_id <> p_destination FOR UPDATE;
    IF v_source IS NULL OR ((p_permissions & 4) <> 0 AND (v_type <> 11000 OR v_function <> 700 OR v_actions = 0)) THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Invalid SupLAN resource';
    END IF;
    IF p_mode = 1 THEN
        WHILE v_offset <= OCTET_LENGTH(v_channels) DO
            IF SUBSTRING(v_channels, v_offset, 4) = UNHEX(LPAD(HEX(p_channel), 8, '0')) THEN SET v_found = TRUE; END IF;
            SET v_offset = v_offset + 4;
        END WHILE;
        IF v_device_virtual <> 0 OR v_source_virtual <> 0 OR (v_flags & 524288) = 0
            OR v_root IS NULL OR v_root NOT BETWEEN 1 AND 4294967294 OR v_channels IS NULL
            OR MOD(OCTET_LENGTH(v_channels), 4) <> 0 OR NOT v_found THEN
            SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Invalid SupLAN peer resource';
        END IF;
    END IF;
    IF NOT p_allow THEN LEAVE proc; END IF;
    SET v_done = FALSE;
    OPEN accepted;
    coverage_loop: LOOP
        FETCH accepted INTO v_grant;
        IF v_done THEN LEAVE coverage_loop; END IF;
        SET v_coverage = v_coverage | v_grant;
    END LOOP;
    CLOSE accepted;
    IF (v_coverage & 2) <> 0 THEN SET v_coverage = v_coverage | 1; END IF;
    SET v_missing = p_permissions & ~v_coverage;
    IF (v_missing & 2) <> 0 THEN SET v_missing = v_missing & 6; END IF;
    IF v_missing = 0 THEN LEAVE proc; END IF;
    SET v_done = FALSE;
    SELECT id, status, permissions, peer_requested, source_device_id, source_type, source_function
        INTO v_entry, v_status, v_old_permissions, v_peer, v_old_source, v_old_type, v_old_function
        FROM supla_suplan_acl WHERE user_id = p_user AND destination_device_id = p_destination
          AND source_channel_id = p_channel AND open_request = 1 FOR UPDATE;
    IF v_entry IS NULL THEN
        INSERT INTO supla_suplan_acl (user_id, source_device_id, source_channel_id, destination_device_id,
            origin, permissions, status, peer_requested, source_type, source_function, revision, created_at, open_request)
        VALUES (p_user, v_source, p_channel, p_destination, 2, v_missing, 1, p_mode = 1, v_type, v_function, 1, UTC_TIMESTAMP(), 1);
    ELSEIF v_status = 1 THEN
        IF v_old_source <> v_source OR v_old_type <> v_type OR v_old_function <> v_function OR v_peer IS NULL THEN
            SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Stale SupLAN request';
        END IF;
        SET v_missing = v_old_permissions | v_missing;
        IF (v_missing & 2) <> 0 THEN SET v_missing = v_missing & 6; END IF;
        IF v_missing <> v_old_permissions OR (p_mode = 1 AND NOT v_peer) THEN
            UPDATE supla_suplan_acl SET permissions = v_missing, peer_requested = (v_peer OR p_mode = 1),
                revision = revision + 1 WHERE id = v_entry;
        END IF;
    END IF;
END$$

DROP PROCEDURE IF EXISTS `supla_suplan_accept_identity`$$
CREATE PROCEDURE `supla_suplan_accept_identity`(
    IN p_user INT, IN p_device INT, IN p_root BIGINT UNSIGNED, IN p_channels BLOB
)
    NOT DETERMINISTIC MODIFIES SQL DATA SQL SECURITY DEFINER
BEGIN
    DECLARE v_lock INT DEFAULT NULL;
    DECLARE v_channel BIGINT UNSIGNED;
    DECLARE v_previous BIGINT UNSIGNED DEFAULT 0;
    DECLARE v_offset INT DEFAULT 1;

    IF @@in_transaction = 0 OR p_root IS NULL OR p_root NOT BETWEEN 1 AND 4294967294
        OR p_channels IS NULL OR OCTET_LENGTH(p_channels) > 512 OR MOD(OCTET_LENGTH(p_channels), 4) <> 0 THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Invalid accepted SupLAN identity';
    END IF;

    SELECT id INTO v_lock FROM supla_user WHERE id = p_user FOR UPDATE;
    IF v_lock IS NULL THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Unknown SupLAN account';
    END IF;

    SET v_lock = NULL;
    SELECT id INTO v_lock FROM supla_iodevice
        WHERE id = p_device AND user_id = p_user AND is_virtual = 0 AND (flags & 524288) <> 0 FOR UPDATE;
    IF v_lock IS NULL THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Invalid SupLAN identity device';
    END IF;

    WHILE v_offset <= OCTET_LENGTH(p_channels) DO
        SET v_channel = CONV(HEX(SUBSTRING(p_channels, v_offset, 4)), 16, 10);
        IF v_channel <= v_previous OR v_channel > 2147483647 THEN
            SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Invalid SupLAN identity channel order';
        END IF;
        SET v_lock = NULL;
        SELECT id INTO v_lock FROM supla_dev_channel
            WHERE id = v_channel AND user_id = p_user AND iodevice_id = p_device FOR UPDATE;
        IF v_lock IS NULL THEN
            SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Invalid SupLAN identity channel owner';
        END IF;
        SET v_previous = v_channel;
        SET v_offset = v_offset + 4;
    END WHILE;

    UPDATE supla_iodevice SET suplan_root_epoch = p_root, suplan_accepted_channels = p_channels
        WHERE id = p_device AND user_id = p_user
          AND NOT (suplan_root_epoch <=> p_root AND suplan_accepted_channels <=> p_channels);
END$$

DROP PROCEDURE IF EXISTS `supla_suplan_changed_ack`$$
CREATE PROCEDURE `supla_suplan_changed_ack`(
    IN p_user INT, IN p_peer INT, IN p_revision BIGINT UNSIGNED
)
    NOT DETERMINISTIC MODIFIES SQL DATA SQL SECURITY DEFINER
BEGIN
    DECLARE v_lock INT DEFAULT NULL;
    IF @@in_transaction = 0 THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'SupLAN requires caller transaction';
    END IF;
    SELECT id INTO v_lock FROM supla_user WHERE id = p_user FOR UPDATE;
    IF v_lock IS NULL THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Unknown SupLAN account';
    END IF;
    UPDATE supla_suplan_peer_state SET dirty = 0
        WHERE user_id = p_user AND id = p_peer AND change_revision = p_revision AND dirty = 1;
END$$

DROP PROCEDURE IF EXISTS `supla_suplan_cleanup`$$
CREATE PROCEDURE `supla_suplan_cleanup`(IN p_user INT, IN p_device INT)
    NOT DETERMINISTIC MODIFIES SQL DATA SQL SECURITY DEFINER
BEGIN
    DECLARE v_done BOOLEAN DEFAULT FALSE;
    DECLARE v_lock INT DEFAULT NULL;
    DECLARE v_existing INT DEFAULT NULL;
    DECLARE v_id INT;
    DECLARE v_source INT;
    DECLARE v_destination INT;
    DECLARE pairs CURSOR FOR SELECT id, source_device_id, destination_device_id FROM supla_suplan_peer_state
        WHERE user_id = p_user AND (source_device_id = p_device OR destination_device_id = p_device)
        ORDER BY source_device_id, destination_device_id FOR UPDATE;
    DECLARE CONTINUE HANDLER FOR NOT FOUND SET v_done = TRUE;
    IF @@in_transaction = 0 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'SupLAN requires caller transaction'; END IF;
    SELECT id INTO v_lock FROM supla_user WHERE id = p_user FOR UPDATE;
    IF v_lock IS NULL THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Unknown SupLAN account'; END IF;
    SET v_done = FALSE;
    SELECT id INTO v_existing FROM supla_iodevice WHERE id = p_device AND user_id = p_user FOR UPDATE;
    IF v_existing IS NOT NULL THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'SupLAN device still exists';
    END IF;
    SET v_done = FALSE;
    OPEN pairs;
    pair_loop: LOOP
        FETCH pairs INTO v_id, v_source, v_destination;
        IF v_done THEN LEAVE pair_loop; END IF;
        UPDATE supla_suplan_peer_state SET source_removed = IF(v_source = p_device, 1, source_removed),
            destination_removed = IF(v_destination = p_device, 1, destination_removed) WHERE id = v_id;
        CALL supla_suplan_project(p_user, v_source, v_destination, FALSE);
        UPDATE supla_suplan_peer_state SET source_empty_acked = IF(v_source = p_device, 1, source_empty_acked),
            destination_empty_acked = IF(v_destination = p_device, 1, destination_empty_acked) WHERE id = v_id;
        UPDATE supla_suplan_peer_state SET destination_empty_acked = 1
            WHERE id = v_id AND source_removed = 1 AND provisioned_root_epoch = 0 AND provisioned_peer_generation = 0;
        DELETE FROM supla_suplan_peer_state WHERE id = v_id AND source_empty_acked = 1 AND destination_empty_acked = 1;
    END LOOP;
    CLOSE pairs;
END$$

DROP PROCEDURE IF EXISTS `supla_suplan_observe_root`$$
CREATE PROCEDURE `supla_suplan_observe_root`(IN p_user INT, IN p_peer INT)
    NOT DETERMINISTIC MODIFIES SQL DATA SQL SECURITY DEFINER
BEGIN
    DECLARE v_lock INT DEFAULT NULL;
    IF @@in_transaction = 0 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'SupLAN requires caller transaction'; END IF;
    SELECT id INTO v_lock FROM supla_user WHERE id = p_user FOR UPDATE;
    IF v_lock IS NULL THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Unknown SupLAN account'; END IF;
    UPDATE supla_suplan_peer_state a LEFT JOIN supla_iodevice s ON s.id = a.source_device_id AND s.user_id = a.user_id
        SET a.source_empty_acked = 1
        WHERE a.user_id = p_user AND a.id = p_peer AND a.lifecycle = 2 AND a.source_empty_acked = 0
          AND (a.source_removed = 1 OR (a.provisioned_root_epoch <> 0 AND s.suplan_root_epoch IS NOT NULL
              AND s.suplan_accepted_channels IS NOT NULL AND s.suplan_root_epoch <> a.provisioned_root_epoch));
    DELETE FROM supla_suplan_peer_state WHERE user_id = p_user AND id = p_peer
        AND source_empty_acked = 1 AND destination_empty_acked = 1 AND (source_removed = 1 OR destination_removed = 1);
    UPDATE supla_suplan_peer_state SET lifecycle = 3 WHERE user_id = p_user AND id = p_peer
        AND source_empty_acked = 1 AND destination_empty_acked = 1;
END$$

DROP PROCEDURE IF EXISTS `supla_suplan_peer_ack`$$
CREATE PROCEDURE `supla_suplan_peer_ack`(
    IN p_user INT, IN p_peer INT, IN p_root BIGINT UNSIGNED, IN p_generation BIGINT UNSIGNED,
    IN p_revision BIGINT UNSIGNED, IN p_side INT, IN p_empty BOOLEAN
)
    NOT DETERMINISTIC MODIFIES SQL DATA SQL SECURITY DEFINER
BEGIN
    DECLARE v_lock INT DEFAULT NULL;
    DECLARE v_peer INT DEFAULT NULL;
    IF @@in_transaction = 0 OR p_side IS NULL OR p_side NOT IN (1, 2) OR p_empty IS NULL
        OR p_empty NOT IN (0, 1) OR p_root IS NULL OR p_root NOT BETWEEN 1 AND 4294967294 THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Invalid SupLAN ACK';
    END IF;
    SELECT id INTO v_lock FROM supla_user WHERE id = p_user FOR UPDATE;
    IF v_lock IS NULL THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Unknown SupLAN account'; END IF;
    SELECT a.id INTO v_peer FROM supla_suplan_peer_state a
        LEFT JOIN supla_iodevice s ON s.id = a.source_device_id AND s.user_id = a.user_id
        WHERE a.id = p_peer AND a.user_id = p_user AND a.peer_generation = p_generation AND a.acl_revision = p_revision
          AND ((p_empty = 1 AND OCTET_LENGTH(a.canonical_acl) = 0 AND a.lifecycle IN (2, 3) AND a.provisioned_root_epoch = p_root)
            OR (p_empty = 0 AND OCTET_LENGTH(a.canonical_acl) > 0 AND a.lifecycle = 1
                AND a.source_removed = 0 AND a.destination_removed = 0 AND s.suplan_root_epoch = p_root
                AND s.suplan_accepted_channels IS NOT NULL
                AND (p_side = 1 OR (a.provisioned_root_epoch = p_root AND a.provisioned_peer_generation = p_generation))))
        FOR UPDATE;
    IF v_peer IS NULL THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Stale SupLAN ACK'; END IF;
    IF p_empty THEN
        UPDATE supla_suplan_peer_state SET source_empty_acked = IF(p_side = 1, 1, source_empty_acked),
            destination_empty_acked = IF(p_side = 2, 1, destination_empty_acked) WHERE id = v_peer;
        DELETE FROM supla_suplan_peer_state WHERE id = v_peer AND source_empty_acked = 1 AND destination_empty_acked = 1
            AND (source_removed = 1 OR destination_removed = 1);
        UPDATE supla_suplan_peer_state SET lifecycle = 3 WHERE id = v_peer
            AND source_empty_acked = 1 AND destination_empty_acked = 1;
    ELSEIF p_side = 1 THEN
        UPDATE supla_suplan_peer_state SET provisioned_root_epoch = p_root, provisioned_peer_generation = p_generation
            WHERE id = v_peer;
    END IF;
END$$

DROP PROCEDURE IF EXISTS `supla_suplan_peer_demand`$$
CREATE PROCEDURE `supla_suplan_peer_demand`(IN p_user INT, IN p_destination INT, IN p_channel INT)
    NOT DETERMINISTIC MODIFIES SQL DATA SQL SECURITY DEFINER
BEGIN
    DECLARE v_lock INT DEFAULT NULL;
    DECLARE v_source INT DEFAULT NULL;
    DECLARE v_acl VARBINARY(534) DEFAULT NULL;
    DECLARE v_offset INT DEFAULT 1;
    DECLARE v_found BOOLEAN DEFAULT FALSE;
    IF @@in_transaction = 0 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'SupLAN requires caller transaction'; END IF;
    SELECT id INTO v_lock FROM supla_user WHERE id = p_user FOR UPDATE;
    IF v_lock IS NULL THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Unknown SupLAN account'; END IF;
    SELECT iodevice_id INTO v_source FROM supla_dev_channel WHERE id = p_channel AND user_id = p_user FOR UPDATE;
    IF v_source IS NULL THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Unknown SupLAN channel'; END IF;
    CALL supla_suplan_project(p_user, v_source, p_destination, TRUE);
    SELECT canonical_acl INTO v_acl FROM supla_suplan_peer_state
        WHERE user_id = p_user AND source_device_id = v_source AND destination_device_id = p_destination FOR UPDATE;
    WHILE v_offset <= OCTET_LENGTH(v_acl) DO
        IF SUBSTRING(v_acl, v_offset, 5) = CONCAT(X'01', UNHEX(LPAD(HEX(p_channel), 8, '0'))) THEN
            SET v_found = TRUE;
        END IF;
        SET v_offset = v_offset + 6;
    END WHILE;
    IF NOT v_found THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'No committed SupLAN authority'; END IF;
END$$

DROP PROCEDURE IF EXISTS `supla_suplan_peer_distrust`$$
CREATE PROCEDURE `supla_suplan_peer_distrust`(
    IN p_user INT, IN p_peer INT, IN p_generation BIGINT UNSIGNED, IN p_revision BIGINT UNSIGNED
)
    NOT DETERMINISTIC MODIFIES SQL DATA SQL SECURITY DEFINER
BEGIN
    DECLARE v_lock INT DEFAULT NULL;
    DECLARE v_peer INT DEFAULT NULL;
    IF @@in_transaction = 0 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'SupLAN requires caller transaction'; END IF;
    SELECT id INTO v_lock FROM supla_user WHERE id = p_user FOR UPDATE;
    IF v_lock IS NULL THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Unknown SupLAN account'; END IF;
    SELECT id INTO v_peer FROM supla_suplan_peer_state
        WHERE user_id = p_user AND id = p_peer AND peer_generation = p_generation AND acl_revision = p_revision
          AND peer_generation < 4294967295 AND change_revision < 18446744073709551615 FOR UPDATE;
    IF v_peer IS NULL THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Stale or exhausted SupLAN distrust'; END IF;
    UPDATE supla_suplan_peer_state SET peer_generation = peer_generation + 1, acl_revision = 1,
        source_empty_acked = 0, destination_empty_acked = 0, dirty = 1, change_revision = change_revision + 1
        WHERE id = v_peer;
END$$

DROP PROCEDURE IF EXISTS `supla_suplan_peer_prepare`$$
CREATE PROCEDURE `supla_suplan_peer_prepare`(
    IN p_user INT, IN p_peer INT, IN p_generation BIGINT UNSIGNED, IN p_revision BIGINT UNSIGNED, IN p_root BIGINT UNSIGNED
)
    NOT DETERMINISTIC MODIFIES SQL DATA SQL SECURITY DEFINER
BEGIN
    DECLARE v_lock INT DEFAULT NULL;
    DECLARE v_peer INT DEFAULT NULL;
    IF @@in_transaction = 0 OR p_root IS NULL OR p_root NOT BETWEEN 1 AND 4294967294 THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Invalid SupLAN preparation';
    END IF;
    SELECT id INTO v_lock FROM supla_user WHERE id = p_user FOR UPDATE;
    IF v_lock IS NULL THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Unknown SupLAN account'; END IF;
    SELECT a.id INTO v_peer FROM supla_suplan_peer_state a
        JOIN supla_iodevice s ON s.id = a.source_device_id AND s.user_id = a.user_id
        WHERE a.id = p_peer AND a.user_id = p_user AND a.peer_generation = p_generation AND a.acl_revision = p_revision
          AND s.suplan_root_epoch = p_root AND s.suplan_accepted_channels IS NOT NULL
          AND a.lifecycle = 1 AND a.source_removed = 0 AND a.destination_removed = 0 FOR UPDATE;
    IF v_peer IS NULL THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Stale SupLAN preparation'; END IF;
END$$

DROP PROCEDURE IF EXISTS `supla_suplan_project`$$
CREATE PROCEDURE `supla_suplan_project`(
    IN p_user INT, IN p_source INT, IN p_destination INT, IN p_create BOOLEAN
)
    NOT DETERMINISTIC MODIFIES SQL DATA SQL SECURITY DEFINER
proc: BEGIN
    DECLARE v_done BOOLEAN DEFAULT FALSE;
    DECLARE v_lock INT DEFAULT NULL;
    DECLARE v_id INT DEFAULT NULL;
    DECLARE v_source_removed BOOLEAN DEFAULT FALSE;
    DECLARE v_destination_removed BOOLEAN DEFAULT FALSE;
    DECLARE v_channel INT;
    DECLARE v_permissions INT;
    DECLARE v_target INT;
    DECLARE v_pair BINARY(8);
    DECLARE v_previous BINARY(8);
    DECLARE v_bindings VARBINARY(560) DEFAULT NULL;
    DECLARE v_old_bindings VARBINARY(560);
    DECLARE v_current INT DEFAULT 0;
    DECLARE v_union INT DEFAULT 0;
    DECLARE v_count INT DEFAULT 0;
    DECLARE v_offset INT;
    DECLARE v_member BOOLEAN;
    DECLARE v_channels VARBINARY(512);
    DECLARE v_root BIGINT UNSIGNED DEFAULT NULL;
    DECLARE v_acl VARBINARY(534) DEFAULT X'';
    DECLARE v_old VARBINARY(534);
    DECLARE v_lifecycle INT;
    DECLARE v_generation BIGINT UNSIGNED;
    DECLARE v_revision BIGINT UNSIGNED;
    DECLARE v_provisioned BIGINT UNSIGNED;
    DECLARE entries CURSOR FOR
        SELECT a.source_channel_id, a.permissions, a.binding_target_channel_id
        FROM supla_v_suplan_valid_acl a
        JOIN supla_dev_channel c ON c.id = a.source_channel_id AND c.is_virtual = 0
        JOIN supla_iodevice s ON s.id = a.source_device_id AND s.user_id = a.user_id
            AND s.is_virtual = 0 AND (s.flags & 524288) <> 0
        JOIN supla_iodevice d ON d.id = a.destination_device_id AND d.user_id = a.user_id
            AND d.is_virtual = 0 AND (d.flags & 524288) <> 0
        WHERE a.user_id = p_user AND a.source_device_id = p_source
            AND a.destination_device_id = p_destination
            AND v_source_removed = 0 AND v_destination_removed = 0
        ORDER BY a.source_channel_id, a.binding_target_channel_id, a.id FOR UPDATE;
    DECLARE CONTINUE HANDLER FOR NOT FOUND SET v_done = TRUE;

    IF @@in_transaction = 0 OR p_source = p_destination OR p_create IS NULL THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Invalid SupLAN projection';
    END IF;
    SELECT id INTO v_lock FROM supla_user WHERE id = p_user FOR UPDATE;
    IF v_lock IS NULL THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Unknown SupLAN account';
    END IF;

    SET v_done = FALSE;
    SELECT id, source_removed, destination_removed INTO v_id, v_source_removed, v_destination_removed
        FROM supla_suplan_peer_state
        WHERE user_id = p_user AND source_device_id = p_source AND destination_device_id = p_destination FOR UPDATE;
    SET v_done = FALSE;
    SELECT suplan_root_epoch, suplan_accepted_channels INTO v_root, v_channels
        FROM supla_iodevice WHERE id = p_source AND user_id = p_user FOR UPDATE;
    SET v_done = FALSE;

    OPEN entries;
    entry_loop: LOOP
        FETCH entries INTO v_channel, v_permissions, v_target;
        IF v_done THEN LEAVE entry_loop; END IF;
        SET v_member = FALSE;
        SET v_offset = 1;
        WHILE v_offset <= OCTET_LENGTH(v_channels) DO
            IF SUBSTRING(v_channels, v_offset, 4) = UNHEX(LPAD(HEX(v_channel), 8, '0')) THEN
                SET v_member = TRUE;
            END IF;
            SET v_offset = v_offset + 4;
        END WHILE;
        IF v_root BETWEEN 1 AND 4294967294 AND v_channels IS NOT NULL
            AND MOD(OCTET_LENGTH(v_channels), 4) = 0 AND v_member THEN
            IF v_current <> 0 AND v_current <> v_channel THEN
                SET v_count = v_count + 1;
                IF v_count > 89 THEN
                    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'SupLAN ACL capacity exceeded';
                END IF;
                SET v_acl = CONCAT(v_acl, X'01', UNHEX(LPAD(HEX(v_current), 8, '0')),
                    UNHEX(LPAD(HEX(IF((v_union & 2) <> 0, v_union & 6, v_union)), 2, '0')));
                SET v_union = 0;
            END IF;
            IF v_target IS NOT NULL THEN
                SET v_pair = UNHEX(CONCAT(LPAD(HEX(v_channel), 8, '0'), LPAD(HEX(v_target), 8, '0')));
                IF NOT (v_previous <=> v_pair) THEN
                    IF OCTET_LENGTH(v_bindings) >= 560 THEN
                        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'SupLAN binding capacity exceeded';
                    END IF;
                    SET v_bindings = CONCAT(IFNULL(v_bindings, X''), v_pair);
                    SET v_previous = v_pair;
                END IF;
            END IF;
            SET v_current = v_channel;
            SET v_union = v_union | v_permissions;
        END IF;
    END LOOP;
    CLOSE entries;
    IF v_current <> 0 THEN
        SET v_count = v_count + 1;
        IF v_count > 89 THEN
            SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'SupLAN ACL capacity exceeded';
        END IF;
        SET v_acl = CONCAT(v_acl, X'01', UNHEX(LPAD(HEX(v_current), 8, '0')),
            UNHEX(LPAD(HEX(IF((v_union & 2) <> 0, v_union & 6, v_union)), 2, '0')));
    END IF;

    IF v_id IS NULL THEN
        IF NOT p_create OR OCTET_LENGTH(v_acl) = 0 THEN LEAVE proc; END IF;
        INSERT INTO supla_suplan_peer_state (user_id, source_device_id, destination_device_id, canonical_acl)
            VALUES (p_user, p_source, p_destination, X'');
        SET v_id = LAST_INSERT_ID();
    END IF;
    SELECT lifecycle, peer_generation, acl_revision, canonical_acl, canonical_bindings, provisioned_root_epoch
        INTO v_lifecycle, v_generation, v_revision, v_old, v_old_bindings, v_provisioned
        FROM supla_suplan_peer_state WHERE id = v_id FOR UPDATE;
    -- NULL means never managed. Keep an explicit withdrawal for offline Destinations.
    IF v_bindings IS NULL AND v_old_bindings IS NOT NULL AND OCTET_LENGTH(v_acl) > 0 THEN
        SET v_bindings = X'';
    END IF;
    IF v_acl = v_old THEN
        IF NOT (v_bindings <=> v_old_bindings) THEN
            UPDATE supla_suplan_peer_state SET canonical_bindings = v_bindings,
                dirty = 1, change_revision = change_revision + 1 WHERE id = v_id;
        END IF;
        LEAVE proc;
    END IF;
    IF OCTET_LENGTH(v_acl) > 0 AND v_lifecycle <> 1 THEN
        IF v_root IS NOT NULL AND v_root = v_provisioned THEN SET v_generation = v_generation + 1; END IF;
        SET v_revision = 1;
        SET v_lifecycle = 1;
    ELSEIF v_revision = 4294967295 THEN
        SET v_generation = v_generation + 1;
        SET v_revision = 1;
    ELSE
        SET v_revision = v_revision + 1;
    END IF;
    IF v_generation > 4294967295 THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'SupLAN generation exhausted';
    END IF;
    IF OCTET_LENGTH(v_acl) = 0 THEN SET v_lifecycle = 2; END IF;
    UPDATE supla_suplan_peer_state SET lifecycle = v_lifecycle, peer_generation = v_generation,
        acl_revision = v_revision, canonical_acl = v_acl, canonical_bindings = v_bindings,
        dirty = 1, change_revision = change_revision + 1,
        source_empty_acked = 0, destination_empty_acked = 0,
        provisioned_root_epoch = IF(OCTET_LENGTH(v_acl) = 0 AND v_root BETWEEN 1 AND 4294967294, v_root, provisioned_root_epoch)
        WHERE id = v_id;
END$$

DROP PROCEDURE IF EXISTS `supla_suplan_resource_cleanup`$$
CREATE PROCEDURE `supla_suplan_resource_cleanup`(IN p_user INT, IN p_channel INT)
    NOT DETERMINISTIC MODIFIES SQL DATA SQL SECURITY DEFINER
BEGIN
    DECLARE v_done BOOLEAN DEFAULT FALSE;
    DECLARE v_lock INT DEFAULT NULL;
    DECLARE v_existing INT DEFAULT NULL;
    DECLARE v_source INT;
    DECLARE v_destination INT;
    DECLARE pairs CURSOR FOR SELECT source_device_id, destination_device_id FROM supla_suplan_peer_state
        WHERE user_id = p_user ORDER BY source_device_id, destination_device_id FOR UPDATE;
    DECLARE CONTINUE HANDLER FOR NOT FOUND SET v_done = TRUE;
    IF @@in_transaction = 0 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'SupLAN requires caller transaction'; END IF;
    SELECT id INTO v_lock FROM supla_user WHERE id = p_user FOR UPDATE;
    IF v_lock IS NULL THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Unknown SupLAN account'; END IF;
    SET v_done = FALSE;
    SELECT id INTO v_existing FROM supla_dev_channel WHERE id = p_channel AND user_id = p_user FOR UPDATE;
    IF v_existing IS NOT NULL THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'SupLAN channel still exists';
    END IF;
    SET v_done = FALSE;
    OPEN pairs;
    pair_loop: LOOP
        FETCH pairs INTO v_source, v_destination;
        IF v_done THEN LEAVE pair_loop; END IF;
        CALL supla_suplan_project(p_user, v_source, v_destination, FALSE);
    END LOOP;
    CLOSE pairs;
END$$

DELIMITER ;

-- The standalone Core fixture starts from the develop schema dump.
INSERT INTO migration_versions (version)
VALUES ('SuplaBundle\\Migrations\\Migration\\Version20261207154421');
