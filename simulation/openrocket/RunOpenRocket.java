// 不開視窗執行 OpenRocket 24.12，把結果寫成 CSV。用法見 simulation/README.md。
// 參數：<火箭.ork> <馬達.eng> <輸出.csv> [發射角度 風速m/s]
import com.google.inject.*; import info.openrocket.core.startup.Application; import info.openrocket.core.plugin.PluginModule;
import info.openrocket.swing.utils.CoreServicesModule; import info.openrocket.core.file.GeneralRocketLoader; import info.openrocket.core.file.motor.GeneralMotorLoader;
import info.openrocket.core.database.motor.*; import info.openrocket.core.motor.*; import info.openrocket.core.simulation.*; import info.openrocket.core.rocketcomponent.*;
import java.io.*; import java.util.*;
public class RunOpenRocket { public static void main(String[] a) throws Exception {
 final ThrustCurveMotorSetDatabase db=new ThrustCurveMotorSetDatabase();
 Application.setInjector(Guice.createInjector(new CoreServicesModule(), new PluginModule(), new AbstractModule(){ protected void configure(){ bind(MotorDatabase.class).toInstance(db); bind(ThrustCurveMotorSetDatabase.class).toInstance(db);} }));
 ThrustCurveMotor motor=null; try(InputStream in=new FileInputStream(a[1])){ for(var b:new GeneralMotorLoader().load(in,a[1])) motor=b.build(); }
 db.addMotor(motor);
 System.err.println("motor "+motor.getDesignation()+" It="+motor.getTotalImpulseEstimate()+" avg="+motor.getAverageThrustEstimate()+" max="+motor.getMaxThrustEstimate()+" burn="+motor.getBurnTimeEstimate()+" m="+motor.getLaunchMass());
 var doc=new GeneralRocketLoader(new File(a[0])).load();
 for(RocketComponent c:doc.getRocket()) if(c instanceof MotorMount mm && mm.isMotorMount()) for(var id:doc.getRocket().getIds()){ var mc=mm.getMotorConfig(id); mc.setMotor(motor); System.err.println("mount "+c.getName()+" "+id);} 
 var sim=doc.getSimulations().get(0); var o=sim.getOptions();
 System.err.println("rod="+o.getLaunchRodLength()+" angle="+Math.toDegrees(o.getLaunchRodAngle())+" wind="+o.getWindSpeedAverage());
 if(a.length>3){ o.setLaunchRodAngle(Math.toRadians(Double.parseDouble(a[3]))); o.getAverageWindModel().setAverage(Double.parseDouble(a[4])); }
 o.setRandomSeed(1); sim.simulate();
 var br=sim.getSimulatedData().getBranch(0); FlightDataType[] t={FlightDataType.TYPE_TIME,FlightDataType.TYPE_ALTITUDE,FlightDataType.TYPE_VELOCITY_Z,FlightDataType.TYPE_VELOCITY_TOTAL,FlightDataType.TYPE_ACCELERATION_Z,FlightDataType.TYPE_ACCELERATION_TOTAL,FlightDataType.TYPE_THRUST_FORCE,FlightDataType.TYPE_DRAG_FORCE,FlightDataType.TYPE_DRAG_COEFF,FlightDataType.TYPE_MASS,FlightDataType.TYPE_STABILITY,FlightDataType.TYPE_POSITION_XY};
 try(PrintWriter w=new PrintWriter(a[2],"UTF-8")){ w.println("t_s,altitude_m,velocity_z_ms,velocity_ms,accel_z_ms2,accel_ms2,thrust_n,drag_n,cd,mass_kg,stability_cal,lateral_m");
  for(int i=0;i<br.getLength();i++){ var sb=new StringBuilder(); for(var x:t){ if(sb.length()>0)sb.append(','); sb.append(String.format(Locale.ROOT,"%.5g",br.get(x).get(i))); } w.println(sb);} 
  for(var e:br.getEvents()) w.println("# "+e.getType().name()+" "+String.format(Locale.ROOT,"%.3f",e.getTime())); }
 System.err.println("apogee "+sim.getSimulatedData().getMaxAltitude()+" vmax "+sim.getSimulatedData().getMaxVelocity()+" hit "+sim.getSimulatedData().getGroundHitVelocity()+" rodv "+sim.getSimulatedData().getLaunchRodVelocity()); System.exit(0);
}}
