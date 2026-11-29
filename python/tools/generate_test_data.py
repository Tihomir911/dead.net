import sqlite3
import random
con = sqlite3.connect("test_deadnet_for_python.db")

cursor = con.cursor()
con.execute("PRAGMA foreign_keys = ON")



for i in range(100):
    status = random.choice(['success' , 'no_connection' , 'test_error'])
    if status == 'no_connection':
        download_mbps = None
        upload_mbps = None
        ping_ms = None
        jitter_ms = None
        packet_loss_percent = None
    if status == 'test_error':
        download_mbps = None
        upload_mbps = None
        ping_ms = None
        jitter_ms = None
        packet_loss_percent = None
    test = (round(random.uniform(55.0 , 90.0), 6), round(random.uniform(57.0 , 67.0) , 6) , round(random.uniform(1.0 , 50.0 ) , 2), round(random.uniform(10.0 , 20.0 ) , 2), random.randint(1 , 30) , random.randint(10 , 20) , round(random.uniform(10 , 50) , 2)  , random.choice(['4G' , 'WI-Fi' , '5G']) , '2026-11-30 15:30 UTC' , status , 1)
    cursor.execute("INSERT INTO measurements (latitude , longitude , download_mbps , upload_mbps , ping_ms , jitter_ms , packet_loss_percent , connection_type , measured_at , status , session_id) VALUES (? , ? , ? , ? , ? , ? , ? , ? , ? , ? , ?)" , test)
    


con.commit()
cursor.execute("SELECT * FROM measurements")
print(cursor.fetchall())

con.close()
