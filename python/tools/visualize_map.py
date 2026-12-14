import sqlite3
import folium 
from folium.plugins import MarkerCluster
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
            
        



map = folium.Map(location=[60.0 , 62.0], zoom_start=5)
layer_success = folium.FeatureGroup(name = "success dot's").add_to(map)
layer_error = folium.FeatureGroup(name = "error dot's").add_to(map)
cluster_succes = MarkerCluster().add_to(layer_success)
cluster_error = MarkerCluster().add_to(layer_error)
layer_route = folium.FeatureGroup(name = "route").add_to(map)
all_lat = []
all_lon = []
date_spisok = []

cursor = con.cursor()



try:
    table_measurements_date = cursor.execute("SELECT session_date FROM daily_sessions")
    table_measurements_date = table_measurements_date.fetchall()
except sqlite3.Error:
    print("запрос на подключение к daily_sessions не прошел")
    con.close()
    sys.exit(1)

for date in table_measurements_date:
    date_spisok.append(date[0])


def choices():
    
    while True:
        
        choice = input("выбери какие точки хочешь посмотреть:\n1. All\n2. Success\n3. Error\nваш выбор - ")
        print("какую дату ты хочешь выбрать:")
        print("\nвсе даты - 0")

        
        for i , date in enumerate(date_spisok , start= 1):
            print(f"{i} ---> {date}")      
        try:
            choice_date = int(input("ваш выбор - "))
        except ValueError:
            print("вы ввели не число")
            continue

        match choice_date:
            case 0:
                choice_date = "all"
            case _:
                if choice_date >= 1 and choice_date <= len(date_spisok):
                    choice_date =  date_spisok[choice_date- 1 ]
                    print(choice_date)
                
                else:
                    print("введено неправильное знaчение")
                    continue
        if  choice in [ "1" , "2" , "3"]:
                    return  choice_date , choice 
        else:
            print("вы ввели не те данные")
        

choice_date , choice = choices()
try:
    if choice_date == "all":
        if choice == "1":
            table_measurements = cursor.execute("SELECT latitude , longitude , download_mbps , upload_mbps , ping_ms , jitter_ms , packet_loss_percent , connection_type , measured_at , status FROM measurements ORDER BY measured_at ASC")
        elif choice == "2":
            table_measurements =  cursor.execute("SELECT latitude , longitude , download_mbps , upload_mbps , ping_ms , jitter_ms , packet_loss_percent , connection_type , measured_at ,  status FROM measurements  WHERE status = ? ORDER BY measured_at ASC" , ("success",))
        elif choice == "3":
            table_measurements = cursor.execute("SELECT latitude , longitude , download_mbps , upload_mbps , ping_ms , jitter_ms , packet_loss_percent , connection_type , measured_at ,  status FROM measurements WHERE status = ? ORDER BY measured_at ASC" , ("error",))   
    else:
        if choice == "1":
                table_measurements = cursor.execute("SELECT latitude , longitude , download_mbps , upload_mbps , ping_ms , jitter_ms , packet_loss_percent , connection_type , measured_at , status FROM measurements JOIN daily_sessions ON daily_sessions.id = measurements.session_id WHERE daily_sessions.session_date = ? ORDER BY measured_at ASC " , (choice_date,))
        elif choice == "2":
                table_measurements =  cursor.execute("SELECT latitude , longitude , download_mbps , upload_mbps , ping_ms , jitter_ms , packet_loss_percent , connection_type , measured_at ,  status FROM measurements JOIN daily_sessions ON daily_sessions.id = measurements.session_id WHERE status = ? AND daily_sessions.session_date = ? ORDER BY measured_at ASC" , ("success", choice_date,))
        elif choice == "3":
                table_measurements = cursor.execute("SELECT latitude , longitude , download_mbps , upload_mbps , ping_ms , jitter_ms , packet_loss_percent , connection_type , measured_at ,  status FROM measurements JOIN daily_sessions ON daily_sessions.id = measurements.session_id WHERE status = ? AND daily_sessions.session_date = ? ORDER BY measured_at ASC" , ("error", choice_date,))   
    table_measurements = table_measurements.fetchall()
    
except sqlite3.Error:
    print("вывод не может быть выполенен: оишбка при запросе к таблицам в базе данных")
    con.close()
    sys.exit(1)

coordinate_marshrute = []

for i in table_measurements:
    for_folium = (i[0] , i[1] )
    marker_color = i[9] 
    
            
    
    

    if marker_color == "success":
        marker_color =  "green"
    elif marker_color == "error":
        marker_color = "red"

    latitude = i[0]
    longitude = i[1]
    status = i[9]
    download = i[2]
    upload = i[3]
    ping = i[4]
    jitter = i[5]
    packet_loss = i[6]
    connection = i[7]
    date = i[8]
    

    if download is None:
        download = "нет данных скорости загрузки"
    else:
        download = f"{download}Mbps"
    if upload is None:
        upload = "нет данных о скорости отдачи"
    else:
        upload = f"{upload}Mbps"
    if ping is None:
        ping = "нет данных о задержки соединения"
    else:
        ping = f"{ping}ms"
    if jitter is None:
        jitter = "нет данных о колебании задержки"
    else:
       jitter = f"{jitter}ms"
    if packet_loss is None:
        packet_loss = "нет данных о потери пакетов"
    else:
        packet_loss = f"{packet_loss}%"
    if connection is None:
        connection = "нет данных о типе соединения"
    else:
        connection = f"{connection}"
    if date is None:
        date = "нет данных о дате"
    else:
        date = f"{date}"
    
    
    if latitude is None or longitude is None:
        print("таких кординат нет")
        continue
    else:
        all_lat.append(latitude)
        all_lon.append(longitude)
        coordinate_marshrute.append(for_folium) 


    dot_for_map = folium.Popup(f"status - {status}<br>download - {download}<br>upload - {upload}<br>ping - {ping}<br>jitter - {jitter}<br>packet_loss - {packet_loss}<br> connection_type - {connection}<br> date - {date}", max_width=400)
    marker_icon = folium.Icon(color=marker_color)

    
    if status == "success":
        folium.Marker(location=for_folium , icon=marker_icon , popup=dot_for_map ).add_to(cluster_succes)
    if status == "error":
        folium.Marker(location=for_folium , icon=marker_icon , popup=dot_for_map ).add_to(cluster_error)

    
    print("\n=== измерение ===")
    print(f"широта - {latitude}\nдолгота - {longitude}\nстатус - {status}\nскорость загрузки - {download}\n скорость отдачи {upload}\nзадержка {ping}\nколебание задержки - {jitter}\nпотеря пакетов {packet_loss}\nтип соединения {connection}\nдата и время измерения - {date}")

if len(coordinate_marshrute) < 2:
    print("недостаточно элементов")
else:
    folium.PolyLine(locations= coordinate_marshrute , color = "red" , weight = 4 , opacity = 0.8 , tooltip= "маршрут").add_to(layer_route)

folium.LayerControl().add_to(map)


if not all_lat or not all_lon:
    print("по выбранным параметрам измерения не найдены")

else:
    min_lat = min(all_lat)
    max_lat = max(all_lat)

    min_lon = min(all_lon)
    max_lon = max(all_lon)

    all_coordinates = [[min_lat,min_lon] , [max_lat,max_lon]]
    map.fit_bounds(all_coordinates)
    

html = connect / "deadnetTEST_map_3000_demon.html"
map.save(html)
print(coordinate_marshrute)
con.close()


