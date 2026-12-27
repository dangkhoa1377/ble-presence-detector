import mysql.connector
from config import DB_HOST, DB_USER, DB_PASS, DB_NAME

def get_conn(use_db=True):
    cfg = {"host": DB_HOST, "user": DB_USER, "password": DB_PASS}
    if use_db:
        cfg["database"] = DB_NAME
    return mysql.connector.connect(**cfg)

def init_db():
    conn = get_conn(use_db=False)
    cur = conn.cursor()
    cur.execute(f"CREATE DATABASE IF NOT EXISTS {DB_NAME} CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci")
    cur.execute(f"USE {DB_NAME}")

    cur.execute("""
        CREATE TABLE IF NOT EXISTS users_devices (
            mac_address VARCHAR(18) PRIMARY KEY,
            label VARCHAR(50) NOT NULL,
            is_present BOOLEAN DEFAULT FALSE,
            last_rssi FLOAT,
            last_seen DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
        )
    """)

    cur.execute("""
        CREATE TABLE IF NOT EXISTS presence_logs (
            id INT AUTO_INCREMENT PRIMARY KEY,
            mac_address VARCHAR(18) NOT NULL,
            label VARCHAR(50) NOT NULL,
            event_type VARCHAR(20) NOT NULL,
            rssi FLOAT,
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP
        )
    """)
    conn.commit()
    cur.close()
    conn.close()
    print("✅ Da san sang MySQL Database!")

def save_event(mac, label, ev_type, rssi):
    is_in = (ev_type == "ARRIVAL")
    conn = get_conn()
    cur = conn.cursor()

    cur.execute("""
        INSERT INTO users_devices (mac_address, label, is_present, last_rssi, last_seen)
        VALUES (%s, %s, %s, %s, NOW())
        ON DUPLICATE KEY UPDATE
            label = VALUES(label),
            is_present = VALUES(is_present),
            last_rssi = VALUES(last_rssi),
            last_seen = NOW()
    """, (mac, label, is_in, rssi))

    cur.execute("""
        INSERT INTO presence_logs (mac_address, label, event_type, rssi)
        VALUES (%s, %s, %s, %s)
    """, (mac, label, ev_type, rssi))

    conn.commit()
    cur.close()
    conn.close()

def get_room_status():
    conn = get_conn()
    cur = conn.cursor(dictionary=True)

    cur.execute("""
        SELECT mac_address, label, last_rssi, DATE_FORMAT(last_seen, '%H:%i:%s %d/%m/%Y') AS last_seen
        FROM users_devices
        WHERE is_present = TRUE
        ORDER BY last_seen DESC
    """)
    present = cur.fetchall()

    cur.execute("""
        SELECT id, mac_address, label, event_type, rssi, DATE_FORMAT(created_at, '%H:%i:%s %d/%m/%Y') AS created_at
        FROM presence_logs
        ORDER BY id DESC
        LIMIT 20
    """)
    logs = cur.fetchall()

    cur.close()
    conn.close()
    return {"in_room_count": len(present), "present_devices": present, "recent_logs": logs}