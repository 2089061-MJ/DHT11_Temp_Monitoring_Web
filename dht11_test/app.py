from flask import Flask, request, jsonify, render_template
import mysql.connector
from datetime import datetime

app = Flask(__name__)

db = mysql.connector.connect(
    host="localhost",
    user="root",
    password="test0123", 
    database="sensor_db"
)
cursor = db.cursor()

cursor.execute("""
CREATE TABLE IF NOT EXISTS temperature_data (
    id INT AUTO_INCREMENT PRIMARY KEY,
    temp FLOAT,
    created DATETIME DEFAULT CURRENT_TIMESTAMP
)
""")
db.commit()

@app.route('/data', methods=['POST'])
def receive_data():
    data = request.get_json()
    temp = data.get('temp')
    if temp is None:
        return jsonify({"error": "온도 데이터를 받지 못했습니다."}), 400

    cursor.execute("INSERT INTO temperature_data (temp) VALUES (%s)", (temp,))
    db.commit()
    print(f" 온도 데이터 수신: {temp}°C")
    return jsonify({"status": "ok"})

@app.route('/api/data')
def get_data():
    cursor.execute("SELECT temp, created FROM temperature_data ORDER BY id DESC LIMIT 30")
    rows = cursor.fetchall()
    return jsonify([
        {"temp": r[0], "created": r[1].strftime("%H:%M:%S")}
        for r in rows
    ])

@app.route('/')
def index():
    return render_template('index.html')

if __name__ == '__main__':
    app.run(host='192.168.0.14', port=5000)
