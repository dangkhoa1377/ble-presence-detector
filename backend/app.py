from flask import Flask, request, jsonify, render_template
from flask_cors import CORS
from db import init_db, save_event, get_room_status

app = Flask(__name__)
CORS(app)

@app.route('/')
def index():
    return render_template('index.html')

@app.route('/api/events', methods=['POST'])
def api_events():
    data = request.get_json()
    if not data:
        return jsonify({"error": "Invalid JSON"}), 400

    mac = data.get("mac")
    label = data.get("label", "Guest")
    ev_type = data.get("event")
    rssi = data.get("rssi", 0.0)

    try:
        save_event(mac, label, ev_type, rssi)
        print(f"[SAVED] {ev_type} | {label} ({mac}) | {rssi} dBm")
        return jsonify({"status": "success"}), 201
    except Exception as e:
        print(f"[DB ERROR] {e}")
        return jsonify({"error": str(e)}), 500

@app.route('/api/status', methods=['GET'])
def api_status():
    try:
        return jsonify(get_room_status()), 200
    except Exception as e:
        return jsonify({"error": str(e)}), 500

if __name__ == '__main__':
    init_db()
    app.run(host='0.0.0.0', port=5000, debug=True)