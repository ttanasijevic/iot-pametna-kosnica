from flask import Flask, request, jsonify
from datetime import datetime

import os
import secrets
app = Flask(__name__)
API_KEY = os.environ["KOSNICA_API_KEY"]



@app.route("/", methods=["GET"])
def home():
    return "Server pametne kosnice radi!"


@app.route("/sensor-data", methods=["POST"])
def receive_sensor_data():

    # 1. Provera API kljuca
    received_key = request.headers.get("X-API-Key", "")

    if not secrets.compare_digest(
        received_key.encode("utf-8"),
        API_KEY.encode("utf-8")
    ):
        return jsonify({"error": "Unauthorized"}), 401

    # 2. Preuzimanje JSON podataka
    data = request.get_json(silent=True)

    if not isinstance(data, dict):
        return jsonify({"error": "Neispravni JSON podaci"}), 400

    # 3. Ispis podataka sa senzora
    print("\n--- NOVO OCITAVANJE ---")
    print("Vreme:", datetime.now())
    print("Temperatura:", data.get("temperature"), "C")
    print("Vlaznost:", data.get("humidity"), "%")
    print("X osa:", data.get("acceleration_x_raw"))
    print("Y osa:", data.get("acceleration_y_raw"))
    print("Z osa:", data.get("acceleration_z_raw"))
    print("Tezina RAW:", data.get("weight_raw"))
    print("-----------------------", flush=True)

    # 4. Odgovor ESP32 uredjaju
    return jsonify({
        "status": "success",
        "message": "Podaci su primljeni"
    }), 200

if __name__ == "__main__":
    app.run(host="127.0.0.1", port=5000)