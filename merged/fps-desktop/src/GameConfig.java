import java.util.HashMap;
import java.util.Map;

public class GameConfig {
    public int width = 1280;
    public int height = 720;
    public String displayMode = "Windowed";
    public boolean vSync = false;
    public int fpsCap = 120;

    public String overallPreset = "High";
    public String textureQuality = "High";
    public String shadowQuality = "High";
    public String antiAliasing = "FXAA";
    public String anisotropicFiltering = "8x";
    public String effectsQuality = "High";

    public boolean rayTracing = false;
    public boolean ambientOcclusion = true;
    public boolean globalIllumination = true;
    public boolean volumetricLighting = true;
    public String tessellation = "Medium";
    public String particleEffects = "High";

    public int drawDistance = 100;
    public int textureStreamingBudget = 2048;
    public String dynamicResolution = "Off";
    public int shadowDistance = 100;
    public int lod = 100;

    public boolean hdr = false;
    public int brightness = 0;
    public int contrast = 100;
    public int saturation = 100;
    public int fov = 75;
    public boolean motionBlur = false;
    public String refreshSync = "Default";

    public static final String[] RESOLUTIONS = new String[]{"1280x720", "1600x900", "1920x1080", "2560x1440"};

    public static String getResolutionLabel(int width, int height) {
        return width + "x" + height;
    }

    public static int[] parseResolution(String label) {
        String[] parts = label.split("x");
        return new int[]{Integer.parseInt(parts[0]), Integer.parseInt(parts[1])};
    }

    public void applyOverallPreset() {
        switch (overallPreset) {
            case "Low" -> {
                textureQuality = "Low";
                shadowQuality = "Low";
                antiAliasing = "None";
                anisotropicFiltering = "Off";
                effectsQuality = "Low";
                tessellation = "Off";
                particleEffects = "Low";
                ambientOcclusion = false;
                globalIllumination = false;
                volumetricLighting = false;
                rayTracing = false;
                drawDistance = 70;
                shadowDistance = 60;
                lod = 60;
                dynamicResolution = "Auto";
            }
            case "Medium" -> {
                textureQuality = "Medium";
                shadowQuality = "Medium";
                antiAliasing = "FXAA";
                anisotropicFiltering = "4x";
                effectsQuality = "Medium";
                tessellation = "Low";
                particleEffects = "Medium";
                ambientOcclusion = true;
                globalIllumination = false;
                volumetricLighting = false;
                rayTracing = false;
                drawDistance = 90;
                shadowDistance = 85;
                lod = 85;
                dynamicResolution = "Off";
            }
            case "High" -> {
                textureQuality = "High";
                shadowQuality = "High";
                antiAliasing = "FXAA";
                anisotropicFiltering = "8x";
                effectsQuality = "High";
                tessellation = "Medium";
                particleEffects = "High";
                ambientOcclusion = true;
                globalIllumination = true;
                volumetricLighting = true;
                rayTracing = false;
                drawDistance = 110;
                shadowDistance = 110;
                lod = 105;
                dynamicResolution = "Off";
            }
            case "Ultra" -> {
                textureQuality = "Ultra";
                shadowQuality = "Ultra";
                antiAliasing = "TAA";
                anisotropicFiltering = "16x";
                effectsQuality = "Ultra";
                tessellation = "High";
                particleEffects = "Ultra";
                ambientOcclusion = true;
                globalIllumination = true;
                volumetricLighting = true;
                rayTracing = true;
                drawDistance = 135;
                shadowDistance = 135;
                lod = 120;
                dynamicResolution = "Off";
            }
            case "Epic" -> {
                textureQuality = "Epic";
                shadowQuality = "Epic";
                antiAliasing = "TAA";
                anisotropicFiltering = "16x";
                effectsQuality = "Epic";
                tessellation = "High";
                particleEffects = "Epic";
                ambientOcclusion = true;
                globalIllumination = true;
                volumetricLighting = true;
                rayTracing = true;
                drawDistance = 155;
                shadowDistance = 155;
                lod = 130;
                dynamicResolution = "Off";
            }
            default -> {
            }
        }
    }

    public int getRayCount() {
        int base = switch (overallPreset) {
            case "Low" -> 220;
            case "Medium" -> 320;
            case "Ultra" -> 620;
            case "Epic" -> 760;
            default -> 480;
        };

        if ("TAA".equals(antiAliasing)) base += 40;
        if ("MSAA".equals(antiAliasing)) base += 20;
        if (rayTracing) base += 40;
        if ("Epic".equals(shadowQuality)) base += 30;
        return Math.max(180, base);
    }

    public double getBaseRenderScale() {
        double scale = switch (overallPreset) {
            case "Low" -> 0.58;
            case "Medium" -> 0.72;
            case "Ultra" -> 1.0;
            case "Epic" -> 1.0;
            default -> 0.86;
        };

        if ("Auto".equals(dynamicResolution)) scale *= 0.92;
        if ("FSR-like".equals(dynamicResolution)) scale *= 0.82;
        if ("Low".equals(textureQuality)) scale *= 0.95;
        return clamp(scale, 0.45, 1.0);
    }

    public int getEnemyCount() {
        int base = switch (overallPreset) {
            case "Low" -> 7;
            case "Medium" -> 10;
            case "Ultra" -> 14;
            case "Epic" -> 16;
            default -> 12;
        };
        return Math.max(5, (int) Math.round(base * (lod / 100.0)));
    }

    public double getMaxRayDistance() {
        return 16.0 + (drawDistance / 100.0) * 10.0;
    }

    public GameConfig copy() {
        return fromMap(toMap());
    }

    public Map<String, String> toMap() {
        Map<String, String> map = new HashMap<>();
        map.put("width", Integer.toString(width));
        map.put("height", Integer.toString(height));
        map.put("displayMode", displayMode);
        map.put("vSync", Boolean.toString(vSync));
        map.put("fpsCap", Integer.toString(fpsCap));

        map.put("overallPreset", overallPreset);
        map.put("textureQuality", textureQuality);
        map.put("shadowQuality", shadowQuality);
        map.put("antiAliasing", antiAliasing);
        map.put("anisotropicFiltering", anisotropicFiltering);
        map.put("effectsQuality", effectsQuality);

        map.put("rayTracing", Boolean.toString(rayTracing));
        map.put("ambientOcclusion", Boolean.toString(ambientOcclusion));
        map.put("globalIllumination", Boolean.toString(globalIllumination));
        map.put("volumetricLighting", Boolean.toString(volumetricLighting));
        map.put("tessellation", tessellation);
        map.put("particleEffects", particleEffects);

        map.put("drawDistance", Integer.toString(drawDistance));
        map.put("textureStreamingBudget", Integer.toString(textureStreamingBudget));
        map.put("dynamicResolution", dynamicResolution);
        map.put("shadowDistance", Integer.toString(shadowDistance));
        map.put("lod", Integer.toString(lod));

        map.put("hdr", Boolean.toString(hdr));
        map.put("brightness", Integer.toString(brightness));
        map.put("contrast", Integer.toString(contrast));
        map.put("saturation", Integer.toString(saturation));
        map.put("fov", Integer.toString(fov));
        map.put("motionBlur", Boolean.toString(motionBlur));
        map.put("refreshSync", refreshSync);
        return map;
    }

    public static GameConfig fromMap(Map<String, String> map) {
        GameConfig cfg = new GameConfig();
        try {
            cfg.width = Integer.parseInt(map.getOrDefault("width", "1280"));
            cfg.height = Integer.parseInt(map.getOrDefault("height", "720"));
            cfg.displayMode = map.getOrDefault("displayMode", "Windowed");
            cfg.vSync = Boolean.parseBoolean(map.getOrDefault("vSync", "false"));
            cfg.fpsCap = Integer.parseInt(map.getOrDefault("fpsCap", "120"));

            cfg.overallPreset = map.getOrDefault("overallPreset", "High");
            cfg.textureQuality = map.getOrDefault("textureQuality", "High");
            cfg.shadowQuality = map.getOrDefault("shadowQuality", "High");
            cfg.antiAliasing = map.getOrDefault("antiAliasing", "FXAA");
            cfg.anisotropicFiltering = map.getOrDefault("anisotropicFiltering", "8x");
            cfg.effectsQuality = map.getOrDefault("effectsQuality", "High");

            cfg.rayTracing = Boolean.parseBoolean(map.getOrDefault("rayTracing", "false"));
            cfg.ambientOcclusion = Boolean.parseBoolean(map.getOrDefault("ambientOcclusion", "true"));
            cfg.globalIllumination = Boolean.parseBoolean(map.getOrDefault("globalIllumination", "true"));
            cfg.volumetricLighting = Boolean.parseBoolean(map.getOrDefault("volumetricLighting", "true"));
            cfg.tessellation = map.getOrDefault("tessellation", "Medium");
            cfg.particleEffects = map.getOrDefault("particleEffects", "High");

            cfg.drawDistance = Integer.parseInt(map.getOrDefault("drawDistance", "100"));
            cfg.textureStreamingBudget = Integer.parseInt(map.getOrDefault("textureStreamingBudget", "2048"));
            cfg.dynamicResolution = map.getOrDefault("dynamicResolution", "Off");
            cfg.shadowDistance = Integer.parseInt(map.getOrDefault("shadowDistance", "100"));
            cfg.lod = Integer.parseInt(map.getOrDefault("lod", "100"));

            cfg.hdr = Boolean.parseBoolean(map.getOrDefault("hdr", "false"));
            cfg.brightness = Integer.parseInt(map.getOrDefault("brightness", "0"));
            cfg.contrast = Integer.parseInt(map.getOrDefault("contrast", "100"));
            cfg.saturation = Integer.parseInt(map.getOrDefault("saturation", "100"));
            cfg.fov = Integer.parseInt(map.getOrDefault("fov", "75"));
            cfg.motionBlur = Boolean.parseBoolean(map.getOrDefault("motionBlur", "false"));
            cfg.refreshSync = map.getOrDefault("refreshSync", "Default");
        } catch (Exception ignored) {
            return new GameConfig();
        }

        cfg.drawDistance = clamp(cfg.drawDistance, 50, 200);
        cfg.textureStreamingBudget = clamp(cfg.textureStreamingBudget, 512, 8192);
        cfg.shadowDistance = clamp(cfg.shadowDistance, 50, 200);
        cfg.lod = clamp(cfg.lod, 50, 200);
        cfg.brightness = clamp(cfg.brightness, -50, 50);
        cfg.contrast = clamp(cfg.contrast, 50, 150);
        cfg.saturation = clamp(cfg.saturation, 50, 150);
        cfg.fov = clamp(cfg.fov, 60, 110);
        cfg.fpsCap = clamp(cfg.fpsCap, 0, 360);

        return cfg;
    }

    private static int clamp(int v, int min, int max) {
        return Math.max(min, Math.min(max, v));
    }

    private static double clamp(double v, double min, double max) {
        return Math.max(min, Math.min(max, v));
    }
}
