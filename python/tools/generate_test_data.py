import sqlite3
import random
from datetime import datetime , timezone , timedelta
from pathlib import Path
import sys

connect = Path(__file__).resolve().parent
database = connect / "test_deadnet_v2.db"

if database.is_file():
    try:
        con = sqlite3.connect(database)
    except sqlite3.Error:
        print("база данных не найдена")
        sys.exit(1)
else:
    print("базы данных не существует")
    sys.exit(1)


cursor = con.cursor()
con.execute("PRAGMA foreign_keys = ON")
today = datetime.now(timezone.utc)
latitude = (45.02)
longitude = (38.96)

try:
    for i in range(99 , -1 , -1):
        interval = timedelta(minutes = i)
        measurement_interval = ( today - interval)
        measured_at = (measurement_interval).isoformat (timespec= "seconds")
        session_date = measurement_interval.date()

        cursor.execute("SELECT id FROM daily_sessions WHERE session_date = ? ", (session_date.isoformat(),))

        result = cursor.fetchone()

        if result is None:
            cursor.execute("INSERT INTO daily_sessions (session_date) VALUES (?)" , (session_date.isoformat(),))
            session_id = cursor.lastrowid
        else:
            session_id = result[0]
    
    
        latitude += round(random.uniform(0.0002 , 0.0005 ), 6)
        longitude += round(random.uniform(0.0002 , 0.0005 ), 6)
    

        if i >= 40 and i <= 60:
            status = ('error')
        else:
            status = ('success')
        connection_type = random.choice(['Ethernet' , 'WiFi' , 'Cellular', 'Unknown'])
    

        if status == 'error':
            download_mbps = None
            upload_mbps = None
            ping_ms = None
            jitter_ms = None
            packet_loss_percent = None
        else:
            download_mbps = round(random.uniform(1.0 , 50.0 ) , 2)
            upload_mbps = round(random.uniform(10.0 , 20.0 ) , 2)
            ping_ms = random.randint(1 , 30)
            jitter_ms = random.randint(10 , 20)
            packet_loss_percent  = round(random.uniform(0 , 5),2)
       
    
        test = (latitude , longitude , download_mbps , upload_mbps , ping_ms , jitter_ms ,  packet_loss_percent ,  connection_type , measured_at , status , session_id)
        cursor.execute("INSERT INTO measurements (latitude , longitude , download_mbps , upload_mbps , ping_ms , jitter_ms , packet_loss_percent , connection_type , measured_at , status , session_id) VALUES (? , ? , ? , ? , ? , ? , ? , ? , ? , ? , ?)" , test)
    con.commit()
    
except sqlite3.Error:
    print("не удалось выполнить генерацию точек")
    con.rollback() 
    con.close() 
    sys.exit(1)

    


cursor.execute("SELECT * FROM measurements")
print(cursor.fetchall())




print(session_date)

print(measured_at)
con.close()
