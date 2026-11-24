from openpyxl import Workbook
from openpyxl.styles import Font, PatternFill, Alignment, Border, Side
from openpyxl.comments import Comment
data = [(-30,63.7306),(-29,60.3223),(-28,57.1180),(-27,54.1043),(-26,51.2386),(-25,48.5994),(-24,46.0860),(-23,43.7182),(-22,41.4868),(-21,39.3832),
(-20,37.3992),(-19,35.5274),(-18,33.7607),(-17,32.0927),(-16,30.5172),(-15,29.0286),(-14,27.6216),(-13,26.2913),(-12,25.0330),(-11,23.8424),
(-10,22.7155),(-9,21.6486),(-8,20.6380),(-7,19.6806),(-6,18.7732),(-5,17.9129),(-4,17.0970),(-3,16.3230),(-2,15.5886),(-1,14.8913),
(0,14.2293),(1,13.6017),(2,13.0057),(3,12.4393),(4,11.9011),(5,11.3894),(6,10.9028),(7,10.4399),(8,9.9995),(9,9.5802),
(10,9.1810),(11,8.8008),(12,8.4385),(13,8.0934),(14,7.7643),(15,7.4506),(16,7.1513),(17,6.8658),(18,6.5934),(19,6.3333),
(20,6.0850),(21,5.8479),(22,5.6213),(23,5.4048),(24,5.1978),(25,5.0000),(26,4.8108),(27,4.6298),(28,4.4566),(29,4.2909),
(30,4.1323),(31,3.9804),(32,3.8349),(33,3.6955),(34,3.5620),(35,3.4340),(36,3.3113),(37,3.1937),(38,3.0809),(39,2.9727),
(40,2.8688),(41,2.7692),(42,2.6735),(43,2.5816),(44,2.4934),(45,2.4087),(46,2.3273),(47,2.2491),(48,2.1739),(49,2.1016),
(50,2.0321),(51,1.9656),(52,1.9015),(53,1.8399),(54,1.7804),(55,1.7232),(56,1.6680),(57,1.6149),(58,1.5636),(59,1.5142),
(60,1.4666),(61,1.4206),(62,1.3763),(63,1.3336),(64,1.2923),(65,1.2526),(66,1.2142),(67,1.1771),(68,1.1413),(69,1.1068),
(70,1.0734),(71,1.0412),(72,1.0100),(73,0.9800),(74,0.9509),(75,0.9228),(76,0.8957),(77,0.8695),(78,0.8441),(79,0.8196),
(80,0.7959),(81,0.7730),(82,0.7508),(83,0.7293),(84,0.7086),(85,0.6885),(86,0.6690),(87,0.6502),(88,0.6320),(89,0.6144),
(90,0.5973),(91,0.5808),(92,0.5647),(93,0.5492),(94,0.5342),(95,0.5196),(96,0.5055),(97,0.4919),(98,0.4786),(99,0.4658),(100,0.4533)]
assert len(data)==131 and [d[0] for d in data]==list(range(-30,101))
F="Arial"; b=Font(name=F,size=10); bold=Font(name=F,size=10,bold=True); blue=Font(name=F,size=10,color="0000FF")
hdr=Font(name=F,bold=True,color="FFFFFF"); hf=PatternFill("solid",fgColor="1F4E78"); yel=PatternFill("solid",fgColor="FFF2CC")
th=Side(style="thin",color="BFBFBF"); bd=Border(left=th,right=th,top=th,bottom=th)
wb=Workbook(); ws=wb.active; ws.title="Thermistor"
ws["A1"]="TEMP1 thermistor: resistance table and expected readings"; ws["A1"].font=Font(name=F,size=13,bold=True)
ws["A2"]="Sensor: 5 kΩ at 25 °C NTC (manual section 11, Resistance Chart). Circuit: +5V – pull-up – sensor – GND; STM8 reads the middle point through 33 kΩ."; ws["A2"].font=b
ins=[("Pull-up resistor (kΩ)",4.7,"Nominal 4.7 kΩ; measured 4.76 (room) and 4.87 (coil) in circuit"),
     ("Supply voltage (V)",5.0,"PROG1 +5V measured 4.976 V; ADC is ratiometric, so counts don't depend on it"),
     ("ADC full scale (counts)",1023,"STM8 10-bit ADC")]
for i,(k,v,n) in enumerate(ins,4):
    ws.cell(i,1,k).font=bold; c=ws.cell(i,2,v); c.font=blue; c.fill=yel; c.border=bd; ws.cell(i,3,n).font=b
r0=8
H=["Temp (°C)","Sensor R (kΩ)","Voltage at TEMP1 pin (V)","ADC counts","Display shows (spot check)","Measured V (spot check)"]
for i,h in enumerate(H,1):
    c=ws.cell(r0,i,h); c.font=hdr; c.fill=hf; c.border=bd; c.alignment=Alignment(wrap_text=True,vertical="center")
for j,(t,rk) in enumerate(data):
    r=r0+1+j
    ws.cell(r,1,t).font=b; c=ws.cell(r,2,rk); c.font=blue; c.number_format="0.0000"
    ws.cell(r,3,f"=$B$5*B{r}/(B{r}+$B$4)").number_format="0.000"
    ws.cell(r,4,f"=ROUND($B$6*B{r}/(B{r}+$B$4),0)").number_format="0"
    for cc in range(1,7):
        ws.cell(r,cc).border=bd
        if cc in (3,4): ws.cell(r,cc).font=b
        if cc in (5,6): ws.cell(r,cc).fill=yel
ws.cell(r0+1,2).comment=Comment("Source: unit manual, section 11 Resistance Chart, as provided by the user.","Claude")
last=r0+len(data)
ws.cell(last+2,1,"Beta (0–25 °C)").font=bold
ws.cell(last+2,2,f"=LN(B{r0+31}/B{r0+56})/(1/273.15-1/298.15)").number_format="0"
ws.cell(last+3,1,"Beta (25–50 °C)").font=bold
ws.cell(last+3,2,f"=LN(B{r0+56}/B{r0+81})/(1/298.15-1/323.15)").number_format="0"
ws.cell(last+4,1,"Yellow cells: enter the display reading and the measured voltage at TEMP1 pin 2 for a few pot settings to confirm the board uses this curve.").font=b
for col,w in zip("ABCDEF",[22,14,16,12,18,18]): ws.column_dimensions[col].width=w
ws.freeze_panes=f"A{r0+1}"
wb.save("/home/claude/work/Thermistor Table.xlsx")
