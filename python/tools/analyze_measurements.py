import sqlite3
from pathlib import Path
import sys
from datetime import datetime
import math

def haversine(start_lat , stop_lat , start_lon , stop_lon ):
    
    haversine_start_lat = math.radians(start_lat)
    haversine_stop_lat = math.radians(stop_lat)

    haversine_start_lon = math.radians(start_lon)
    haversine_stop_lon = math.radians(stop_lon)
    
    Earth = 6371000

    latitude_haversine = haversine_stop_lat - haversine_start_lat
    longitude_haversine = haversine_stop_lon - haversine_start_lon

    auxiliary_significance = math.sin(latitude_haversine / 2)**2 + math.cos(haversine_start_lat) * math.cos(haversine_stop_lat) * math.sin(longitude_haversine / 2)**2

    centre_angle = 2 * math.asin(math.sqrt(auxiliary_significance))

    distance = Earth * centre_angle

    
    return distance

def connect_database(database_name):
    

    print("\n--- DEAD.NET ANALYSIS ---")

    connect = Path(__file__).resolve().parent
    database = connect / database_name

    if database.is_file():
        try:
            con = sqlite3.connect(database)
        except sqlite3.Error:
            print("база данных не найдена")
            sys.exit(1)
    else:
        print("базы данных не существует")
        sys.exit(1)
            
    return con


def analyse_conncections(cursor):
    measurements_total = cursor.execute("SELECT COUNT (*) FROM measurements")
    measurements_total = measurements_total.fetchone()[0]

    print("\n==== ИЗМЕРЕНИЯ ====")
    print(f"всего измерений - {measurements_total}")



    print("\n==== СОЕДИНЕНИЯ ====")

    succes_measurements = cursor.execute("SELECT COUNT (*) FROM measurements WHERE status =  'success'")
    succes_measurements = succes_measurements.fetchone()[0]
    print(f"\nуспешные измерения - {succes_measurements}")

    errors_measurements = cursor.execute("SELECT COUNT (*) FROM measurements WHERE status = 'error'")
    errors_measurements = errors_measurements.fetchone()[0]
    print(f"без соединения - {errors_measurements}")

    if measurements_total > 0:
        precent_succes = round(succes_measurements / measurements_total * 100 , 2 )
        precent_error = round(errors_measurements / measurements_total * 100 , 2)
        print(f"процент соединений с интернетом - {precent_succes} %")
        print(f"процент соединений без интернета - {precent_error} %")
    else:
        print("измерения отсутсвуют")


    print("\n=== СРЕДНИЕ ЗНАЧЕНИЯ СОЕДИНЕНИЯ ===")
    loading_speed = cursor.execute("SELECT AVG(download_mbps) FROM measurements")
    loading_speed = loading_speed.fetchone()[0]

    if loading_speed is None:
        print("нет данных")
    else:
        loading_speed = round(loading_speed , 2)
        print(f"\nсредняя скорость загрузки - {loading_speed} Mbps")

    ping_measurements = cursor.execute("SELECT AVG(ping_ms) FROM measurements")
    ping_measurements = ping_measurements.fetchone()[0]

    if ping_measurements is None:
        print("нет данных")
    else:
        ping_measurements = round(ping_measurements , 2)
        print(f"средний пинг - {ping_measurements} ms")

    upload_measurements = cursor.execute("SELECT AVG(upload_mbps) FROM measurements ")
    upload_measurements = upload_measurements.fetchone()[0]

    if upload_measurements is None:
        print("нет данных")
    else:
        upload_measurements = round(upload_measurements , 2)
        print(f"\nсредняя скорость отдачи - {upload_measurements} Mbps")

    jitter_measurements = cursor.execute("SELECT AVG(jitter_ms) FROM measurements")
    jitter_measurements = jitter_measurements.fetchone()[0]

    if jitter_measurements is None:
        print("нет данных")
    else:
        jitter_measurements = round(jitter_measurements , 2)
        print(f"средний джиттер - {jitter_measurements} ms")


    pack_loss_measurements = cursor.execute ("SELECT AVG(packet_loss_percent) FROM measurements")
    pack_loss_measurements = pack_loss_measurements.fetchone()[0]


    print("\n === МИНИМАЛЬНЫЕ И МАКСИМАЛЬНЫЕ ЗНАЧЕНИЯ ===")

    max_speed_download = cursor.execute("SELECT MAX(download_mbps) FROM measurements")
    max_speed_download = max_speed_download.fetchone()[0]

    min_speed_download = cursor.execute("SELECT MIN(download_mbps) FROM measurements")
    min_speed_download = min_speed_download.fetchone()[0]

    max_speed_upload = cursor.execute("SELECT MAX(upload_mbps) FROM measurements")
    max_speed_upload = max_speed_upload.fetchone()[0]

    min_speed_upload = cursor.execute("SELECT MIN(upload_mbps) FROM measurements")
    min_speed_upload = min_speed_upload.fetchone()[0]

    max_ping = cursor.execute("SELECT MAX(ping_ms) FROM measurements")
    max_ping = max_ping.fetchone()[0]

    min_ping = cursor.execute("SELECT MIN(ping_ms) FROM measurements")
    min_ping = min_ping.fetchone()[0]

    print("\n === donwload === ")
    if max_speed_download is None or min_speed_download is None:
        print("скорость загрузки не найдена")
    else:
        print(f"максимальная скорость загрузки - {max_speed_download} mbps")
        print(f"минимальная скорость загрузки - {min_speed_download} mbps")

    print("\n === upload ===")
    if max_speed_upload is None or min_speed_upload is None:
        print("скорость отдачи не найдена")
    else:
        print(f"максимальная скорость отдачи - {max_speed_upload} mbps")
        print(f"минимальная скорость отдачи - {min_speed_upload} mbps")

    print("\n === ping ===")
    if max_ping is None or min_ping is None:
        print("пинг не найден")
    else:
        print(f"максимальный пинг - {max_ping} ms")   
        print(f"минимальный пинг - {min_ping} ms")

    if pack_loss_measurements is None:
        print("нет данных")
    else:
        pack_loss_measurements = round(pack_loss_measurements , 2)
        print(f"средние потери пакетов - {pack_loss_measurements} %")


def data_statistic(cursor):
    print("\n=== СТАТИСТИКА ПО ДАТАМ ===")

    days_measurements = cursor.execute("SELECT session_date , AVG (download_mbps) , AVG(upload_mbps), SUM (CASE WHEN status = 'error' THEN 1 ELSE 0 END) , COUNT(*) FROM measurements JOIN daily_sessions ON measurements.session_id = daily_sessions.id GROUP BY session_date")

    days_measurements = days_measurements.fetchall()

    for i in days_measurements:
        print(f"\n{i[0]} - {i[4]} измерений")
        print(f"без соединения- {i[3]} измерений")
        if i[1] is None:
            print("нет данных о загрузке")
        else:
            avg_download_speed = round(i[1], 2)
            print(f"средняя скорость соединения - {avg_download_speed} Mbps")
        if i[2] is None:
            print("нет данных о отдаче")
        else:
            avg_upload_speed = round(i[2] , 2 )
            print(f"\nсредняя скорость отдачи - {avg_upload_speed}Mbps")
  


def connection_type(cursor):
    print("\n === СТАТИСТИКА ПО ТИПАМ ПОДКЛЮЧЕНИЯ ===")


    total_measurements = cursor.execute("SELECT connection_type, COUNT(*) , SUM(CASE WHEN status = 'success' THEN 1 ELSE 0 END) , SUM(CASE WHEN status = 'error'  THEN 1 ELSE 0 END) , AVG(download_mbps) , AVG(upload_mbps) , AVG(ping_ms) FROM measurements GROUP BY connection_type ")
    total_measurements = total_measurements.fetchall()


    for i in total_measurements:
        if total_measurements is None:
            print(" *измерения не найдены* ")
        else:
            formula_precent = round(i[2] / i[1] * 100 , 2)

            print(f"\n === {i[0]} ===")
            print(f"всего измерений - {i[1]}")    
            print(f"успешных измерений - {i[2]}")
            print(f"ошибок - {i[3]}")
            print(f"процент успешных - {formula_precent}%")
            if i[4] is None:
                print("среднняя загрузка не найдена")
            else:
                print(f"средняя загрузка - {round(i[4] , 1)} mbps")
            if i[5] is None:
                print("средняя отадача не найдена")
            else:
                print(f"средняя отдача - {round(i[5] , 1)} mbps")
            if i[6] is None:
                print("средний пинг не найден")
            else:
                print(f"средний пинг - {round(i[6] , 1)} ms")


def detect_dead_zones(cursor):
    current_zone = []
    dead_zone = []
    session_id_zone = None
    print("\n === МЕРТВЫЕ ЗОНЫ === ")
    dead_zones = cursor.execute("SELECT id , session_id , latitude , longitude , measured_at , status FROM measurements ORDER BY session_id ASC ,  measured_at ASC")
    dead_zones = dead_zones.fetchall()

    for i in dead_zones:
        if i[1] != session_id_zone and current_zone:
            dead_zone.append(current_zone)
            current_zone = []
        
        if i[5] == 'error':
            current_zone.append(i)
        if i[5] == 'success' and current_zone:
            dead_zone.append(current_zone)
            current_zone = []
        session_id_zone = i[1]

    if current_zone:
        dead_zone.append(current_zone)
    print(f"всего зон - {len(dead_zone)}")
    return dead_zone





def analyze_dead_zones(dead_zone):
    for i , conclution_dead_zone in enumerate(dead_zone , start= 1):
        first_time = datetime.fromisoformat(conclution_dead_zone[0][4])
        end_time = datetime.fromisoformat(conclution_dead_zone[-1][4])
        all_time = end_time - first_time
    
        distance_hold = 0
        
    
    
        start_lat = conclution_dead_zone[0][2]
        stop_lat = conclution_dead_zone[-1][2]
        start_lon = conclution_dead_zone[0][3]
        stop_lon = conclution_dead_zone[-1][3]
    
    
        if start_lat is None or start_lon is None:
            start_coordinates = "нет данных"
        else:
            start_coordinates = round(start_lat , 6) , round(start_lon , 6)
        if stop_lat is None or stop_lon is None:
            stop_coordinates = "нет данных"
        else:
            stop_coordinates = round(stop_lat , 6) , round(stop_lon , 6)
        if start_lat == None or stop_lat == None or start_lon == None or stop_lon == None:
            haversine_lat_and_lon = "нет данных"
        else:
            haversine_lat_and_lon = haversine(start_lat , stop_lat , start_lon , stop_lon)
            haversine_lat_and_lon = round(haversine_lat_and_lon , 2)

        succes_iteration = 0

        for j in range(len(conclution_dead_zone) -1):
            currrent_point = conclution_dead_zone[j]
            next_point = conclution_dead_zone[j+1]
            current_lat = currrent_point[2]
            current_lon = currrent_point[3]
            next_lat = next_point[2]
            next_lon = next_point[3]
        
            if current_lat is None or current_lon is None:
                continue
            if next_lat is None or next_lon is None:
                continue
            else:
            
                conclution_next = haversine(current_lat , next_lat , current_lon , next_lon)
                distance_hold += conclution_next
                succes_iteration += 1

        total_segments = len(conclution_dead_zone) - 1
        distance_hold = round(distance_hold , 2)
        if total_segments == 0:
            distance_output = "недостаточно точек"
        elif succes_iteration == 0 :
            distance_output = "нет данных"
        elif succes_iteration < total_segments:
            distance_output = "расчет неполный"
        else:
            distance_output = "расчет полный"

        print(f"зона №{i} - \n количество измерений - {len(conclution_dead_zone)} \n первое измерение - {conclution_dead_zone[0][4]} \n последнее измерение - {conclution_dead_zone[-1][4]} \n продолжительность измерения - {round(all_time.total_seconds() / 60 , 2)} - минут \n начальные координаты - {start_coordinates} \n конечные координаты - {stop_coordinates}")
                
        print(f"\nпротяженность мертвых зон в метрах- {haversine_lat_and_lon}")
        print(f"протяженность мертвых зон по точкам- {distance_hold}м ({distance_output})\n")

def main():
    con = connect_database("test_missing_metrics.db")
    cursor = con.cursor()
    analyse_conncections(cursor) 
    data_statistic(cursor)
    connection_type(cursor)
    dead_zone = detect_dead_zones(cursor)
    analyze_dead_zones(dead_zone)
    con.close()

if __name__ == "__main__":
    main()

    







# --- DEAD.NET ANALYSIS ---

# ==== ИЗМЕРЕНИЯ ====
# всего измерений - 300

# ==== СОЕДИНЕНИЯ ====

# успешные измерения - 237
# без соединения - 63
# процент соединений с интернетом - 79.0 %
# процент соединений без интернета - 21.0 %

# === СРЕДНИЕ ЗНАЧЕНИЯ СОЕДИНЕНИЯ ===

# средняя скорость загрузки - 25.71 Mbps
# средний пинг - 15.53 ms

# средняя скорость отдачи - 14.92 Mbps
# средний джиттер - 15.04 ms

#  === МИНИМАЛЬНЫЕ И МАКСИМАЛЬНЫЕ ЗНАЧЕНИЯ ===

#  === donwload === 
# максимальная скорость загрузки - 49.95 mbps
# минимальная скорость загрузки - 1.07 mbps

#  === upload ===
# максимальная скорость отдачи - 19.97 mbps
# минимальная скорость отдачи - 10.03 mbps

#  === ping ===
# максимальный пинг - 30.0 ms
# минимальный пинг - 1.0 ms
# средние потери пакетов - 2.52 %

# === СТАТИСТИКА ПО ДАТАМ ===

# 2026-12-14 - 100 измерений
# без соединения- 21 измерений
# средняя скорость соединения - 24.96 Mbps
# средняя скорость отдачи - 14.79Mbps

# 2026-12-15 - 100 измерений
# без соединения- 21 измерений
# средняя скорость соединения - 25.74 Mbps
# средняя скорость отдачи - 14.82Mbps

# 2026-12-16 - 100 измерений
# без соединения- 21 измерений
# средняя скорость соединения - 26.44 Mbps
# средняя скорость отдачи - 15.15Mbps

#  === СТАТИСТИКА ПО ТИПАМ ПОДКЛЮЧЕНИЯ ===

#  === Cellular ===
# всего измерений - 63
# успешных измерений - 47
# ошибок - 16
# процент успешных - 74.6%
# средняя загрузка - 26.5 mbps
# средняя отдача - 14.7 mbps
# средний пинг - 16.7 ms

#  === Ethernet ===
# всего измерений - 73
# успешных измерений - 61
# ошибок - 12
# процент успешных - 83.56%
# средняя загрузка - 26.7 mbps
# средняя отдача - 14.7 mbps
# средний пинг - 15.5 ms

#  === Unknown ===
# всего измерений - 77
# успешных измерений - 63
# ошибок - 14
# процент успешных - 81.82%
# средняя загрузка - 23.8 mbps
# средняя отдача - 14.9 mbps
# средний пинг - 16.0 ms

#  === WiFi ===
# всего измерений - 87
# успешных измерений - 66
# ошибок - 21
# процент успешных - 75.86%
# средняя загрузка - 26.1 mbps
# средняя отдача - 15.3 mbps
# средний пинг - 14.3 ms

#  === МЕРТВЫЕ ЗОНЫ === 
# всего зон - 3
# расчет полный
# зона №1 - 
#  количество измерений - 21 
#  первое измерение - 2026-12-14T17:11:42+00:00 
#  последнее измерение - 2026-12-14T17:31:42+00:00 
#  продолжительность измерения - 20.0 - минут 
#  начальные координаты - (45.033813, 38.974339) 
#  конечные координаты - (45.040911, 38.980965)

# протяженность мертвых зон - 945.52м
# протяженность мертвых зон по точкам - 958.69м

# расчет полный
# зона №2 - 
#  количество измерений - 21 
#  первое измерение - 2026-12-15T17:05:23+00:00 
#  последнее измерение - 2026-12-15T17:25:23+00:00 
#  продолжительность измерения - 20.0 - минут 
#  начальные координаты - (45.033758, 38.973353) 
#  конечные координаты - (45.040669, 38.980292)

# протяженность мертвых зон - 942.25м
# протяженность мертвых зон по точкам - 952.98м

# расчет полный
# зона №3 - 
#  количество измерений - 21 
#  первое измерение - 2026-12-16T01:13:48+00:00 
#  последнее измерение - 2026-12-16T01:33:48+00:00 
#  продолжительность измерения - 20.0 - минут 
#  начальные координаты - (45.033467, 38.974485) 
#  конечные координаты - (45.040877, 38.981109)

# протяженность мертвых зон - 974.58м
# протяженность мертвых зон по точкам - 985.38м