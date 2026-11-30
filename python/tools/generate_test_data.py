import sqlite3
import random
from datetime import datetime , timezone , timedelta


con = sqlite3.connect("test_deadnet_for_python.db")

cursor = con.cursor()
con.execute("PRAGMA foreign_keys = ON")
today = datetime.now(timezone.utc)


for i in range(100):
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
    
    
    latitude = round(random.uniform(55.0 , 65.0) , 6)
    longitude = round(random.uniform(57.0 , 67.0) , 6)
    status = random.choice(['success' , 'no_connection' , 'test_error'])
    connection_type = random.choice(['4G' , 'WI-FI' , '5G'])
    

    if status == 'no_connection' or status == 'test_error':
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
        packet_loss_percent  = round(random.uniform(10 , 15),2)
       
    
    test = (latitude , longitude , download_mbps , upload_mbps , ping_ms , jitter_ms ,  packet_loss_percent ,  connection_type , measured_at , status , session_id)
    cursor.execute("INSERT INTO measurements (latitude , longitude , download_mbps , upload_mbps , ping_ms , jitter_ms , packet_loss_percent , connection_type , measured_at , status , session_id) VALUES (? , ? , ? , ? , ? , ? , ? , ? , ? , ? , ?)" , test)
    


con.commit()
cursor.execute("SELECT * FROM measurements")
print(cursor.fetchall())




print(session_date)

print(measured_at)
con.close()
