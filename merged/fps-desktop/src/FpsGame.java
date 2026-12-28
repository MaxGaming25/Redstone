import javax.swing.*;
import java.awt.*;
import java.awt.event.*;
import java.awt.image.BufferStrategy;
import java.awt.image.BufferedImage;
import java.awt.image.DataBufferInt;
import java.io.File;
import java.io.IOException;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.Iterator;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Random;
import java.util.stream.IntStream;
import javax.imageio.ImageIO;
public class FpsGame extends Canvas implements Runnable, KeyListener, MouseMotionListener, MouseListener {
    private volatile GameConfig config;
    private final Random rng = new Random();

    private JFrame frame;
    private GraphicsDevice fullscreenDevice;
    private boolean running = true;
    private volatile boolean paused = false;
    private volatile boolean menuOpen = false;
    private volatile boolean returnToLauncher = false;

    private Robot mouseRobot;
    private boolean lockMouse = true;
    private boolean ignoreMouseEvent = false;

    private final int mapW = 20;
    private final int mapH = 20;
    private final String[] map = new String[]{
            "11111111111111111111",
            "10000000000000000001",
            "10111101111101111101",
            "10000101000101000001",
            "10110101011101011101",
            "10110100010000000101",
            "10111111010111110101",
            "10000001010000000101",
            "11110101011111110101",
            "10000101000000010101",
            "10111101111111010101",
            "10100000000100010101",
            "10101111110101110101",
            "10100010000100000101",
            "10111010111111110101",
            "10000010000000000101",
            "10111111101111110101",
            "10000000001000000001",
            "10000000000000000001",
            "11111111111111111111"
    };

    private static final int TEX_SIZE = 64;
    private int[] wallTex;
    private int wallTexW = TEX_SIZE;
    private int wallTexH = TEX_SIZE;
    private int[] wallDisp;

    private int[] floorTex;
    private int floorTexW = TEX_SIZE;
    private int floorTexH = TEX_SIZE;
    private int[] floorDisp;

    private final int workerThreads = Math.max(1, Runtime.getRuntime().availableProcessors());

    private final Player player = new Player();
    private final List<Enemy> enemies = new ArrayList<>();
    private final List<Pickup> pickups = new ArrayList<>();

    private final LinkedHashMap<String, WeaponDef> weaponDefs = new LinkedHashMap<>();
    private final Map<String, WeaponState> weaponStates = new HashMap<>();

    private boolean forward;
    private boolean back;
    private boolean left;
    private boolean right;
    private boolean sprint;
    private int wave = 1;

    private long lastNanos;
    private double smoothedFps = 0;

    private BufferedImage frameBuffer;
    private BufferedImage previousFrame;
    private Graphics2D g2;
    private int renderW;
    private int renderH;
    private double dynamicScale;

    private Cursor blankCursor;
    private Cursor defaultCursor;

    public FpsGame(GameConfig config) {
        this.config = config.copy();
        initWeapons();
        generateTextures();
    }

    public void start() {
        setupWindow();
        applyRuntimeConfig(config);
        resetGame();
        new Thread(this, "fps-loop").start();
    }

    private void initWeapons() {
        weaponDefs.put("Pistol", new WeaponDef("Pistol", 28, 4.5, 14, 84, 1.0, 0.012, 1, 0));
        weaponDefs.put("SMG", new WeaponDef("SMG", 16, 10.5, 30, 180, 1.5, 0.02, 1, 700));
        weaponDefs.put("Rifle", new WeaponDef("Rifle", 34, 7.0, 25, 150, 1.8, 0.009, 1, 1200));
        weaponDefs.put("Shotgun", new WeaponDef("Shotgun", 12, 1.2, 8, 56, 2.1, 0.055, 8, 1500));
        weaponDefs.put("Sniper", new WeaponDef("Sniper", 95, 1.0, 5, 35, 2.3, 0.004, 1, 2200));
    }

    private void generateTextures() {
        loadPbrTextures();
        if (wallTex != null && floorTex != null) {
            return;
        }

        wallTex = new int[TEX_SIZE * TEX_SIZE];
        floorTex = new int[TEX_SIZE * TEX_SIZE];
        wallDisp = new int[TEX_SIZE * TEX_SIZE];
        floorDisp = new int[TEX_SIZE * TEX_SIZE];
        wallTexW = floorTexW = TEX_SIZE;
        wallTexH = floorTexH = TEX_SIZE;

        for (int y = 0; y < TEX_SIZE; y++) {
            for (int x = 0; x < TEX_SIZE; x++) {
                int i = y * TEX_SIZE + x;
                boolean mortar = (y % 8 == 0) || (x % 16 == 0);
                int rowOffset = ((y / 8) % 2) * 8;
                boolean darkBrick = ((x + rowOffset) / 16) % 2 == 0;
                int base = darkBrick ? 98 : 115;
                int noise = rng.nextInt(18) - 9;
                int r = clamp(base + 22 + noise, 0, 255);
                int g = clamp(base + 8 + noise, 0, 255);
                int b = clamp(base - 2 + noise, 0, 255);
                if (mortar) {
                    r = 58;
                    g = 56;
                    b = 54;
                }
                wallTex[i] = (r << 16) | (g << 8) | b;
                wallDisp[i] = mortar ? 25 : 160;

                int checker = ((x / 8) + (y / 8)) % 2;
                int fb = checker == 0 ? 45 : 35;
                floorTex[i] = ((fb + 6) << 16) | ((fb + 9) << 8) | (fb + 12);
                floorDisp[i] = checker == 0 ? 140 : 95;
            }
        }
    }

    private void loadPbrTextures() {
        try {
            String base = "H:\\Codex folder\\fps-desktop\\assets\\textures";
            File wallDiffFile = new File(base + "\\brick\\textures\\red_brick_diff_4k.jpg");
            File wallDispFile = new File(base + "\\brick\\textures\\red_brick_disp_4k.png");
            File floorDiffFile = new File(base + "\\pebbles\\textures\\ganges_river_pebbles_diff_4k.jpg");
            File floorDispFile = new File(base + "\\pebbles\\textures\\ganges_river_pebbles_disp_4k.png");

            if (!wallDiffFile.exists() || !floorDiffFile.exists()) {
                return;
            }

            BufferedImage wallImg = ImageIO.read(wallDiffFile);
            BufferedImage wallDispImg = wallDispFile.exists() ? ImageIO.read(wallDispFile) : null;
            BufferedImage floorImg = ImageIO.read(floorDiffFile);
            BufferedImage floorDispImg = floorDispFile.exists() ? ImageIO.read(floorDispFile) : null;

            if (wallImg == null || floorImg == null) {
                return;
            }

            wallTexW = wallImg.getWidth();
            wallTexH = wallImg.getHeight();
            wallTex = wallImg.getRGB(0, 0, wallTexW, wallTexH, null, 0, wallTexW);

            floorTexW = floorImg.getWidth();
            floorTexH = floorImg.getHeight();
            floorTex = floorImg.getRGB(0, 0, floorTexW, floorTexH, null, 0, floorTexW);

            wallDisp = readGrayMap(wallDispImg, wallTexW, wallTexH);
            floorDisp = readGrayMap(floorDispImg, floorTexW, floorTexH);
        } catch (IOException ignored) {
        }
    }

    private int[] readGrayMap(BufferedImage img, int fallbackW, int fallbackH) {
        if (img == null) {
            int[] fallback = new int[fallbackW * fallbackH];
            for (int i = 0; i < fallback.length; i++) fallback[i] = 128;
            return fallback;
        }

        int w = img.getWidth();
        int h = img.getHeight();
        int[] rgb = img.getRGB(0, 0, w, h, null, 0, w);
        int[] gray = new int[w * h];
        for (int i = 0; i < rgb.length; i++) {
            int c = rgb[i];
            int r = (c >> 16) & 255;
            int g = (c >> 8) & 255;
            int b = c & 255;
            gray[i] = (r + g + b) / 3;
        }
        return gray;
    }

    private void setupWindow() {
        frame = new JFrame("Neon Siege Desktop FPS");
        frame.setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);
        frame.setIgnoreRepaint(true);
        frame.add(this);

        fullscreenDevice = GraphicsEnvironment.getLocalGraphicsEnvironment().getDefaultScreenDevice();

        if ("Fullscreen".equals(config.displayMode)) {
            frame.setUndecorated(true);
            fullscreenDevice.setFullScreenWindow(frame);
        } else if ("Borderless".equals(config.displayMode)) {
            frame.setUndecorated(true);
            frame.setExtendedState(JFrame.MAXIMIZED_BOTH);
            frame.setVisible(true);
        } else {
            setPreferredSize(new Dimension(config.width, config.height));
            frame.pack();
            frame.setLocationRelativeTo(null);
            frame.setVisible(true);
        }

        if (!frame.isVisible()) frame.setVisible(true);

        addKeyListener(this);
        addMouseMotionListener(this);
        addMouseListener(this);
        setFocusable(true);
        requestFocus();

        Toolkit toolkit = Toolkit.getDefaultToolkit();
        Image cursorImg = toolkit.createImage(new byte[0]);
        blankCursor = toolkit.createCustomCursor(cursorImg, new Point(0, 0), "blank");
        defaultCursor = Cursor.getDefaultCursor();

        try {
            mouseRobot = new Robot();
        } catch (AWTException ignored) {
            lockMouse = false;
        }

        enableMouseLock();
    }

    private void enableMouseLock() {
        if (!lockMouse) return;
        setCursor(blankCursor);
        recenterMouse();
    }

    private void disableMouseLock() {
        setCursor(defaultCursor);
    }

    private void recenterMouse() {
        if (!lockMouse || mouseRobot == null || !isShowing()) return;
        try {
            Point p = getLocationOnScreen();
            int cx = p.x + getWidth() / 2;
            int cy = p.y + getHeight() / 2;
            ignoreMouseEvent = true;
            mouseRobot.mouseMove(cx, cy);
        } catch (IllegalComponentStateException ignored) {
        }
    }

    private Point getScreenCenter() {
        try {
            Point p = getLocationOnScreen();
            return new Point(p.x + getWidth() / 2, p.y + getHeight() / 2);
        } catch (IllegalComponentStateException e) {
            return new Point(0, 0);
        }
    }

    private void setupRenderTargets() {
        int vw = Math.max(800, getWidth());
        int vh = Math.max(600, getHeight());
        renderW = Math.max(540, (int) (vw * dynamicScale));
        renderH = Math.max(320, (int) (vh * dynamicScale));
        frameBuffer = new BufferedImage(renderW, renderH, BufferedImage.TYPE_INT_RGB);
        previousFrame = new BufferedImage(renderW, renderH, BufferedImage.TYPE_INT_RGB);
    }

    private void applyRuntimeConfig(GameConfig updated) {
        config = updated.copy();
        dynamicScale = config.getBaseRenderScale();
        setupRenderTargets();
    }

    private void resetGame() {
        Point2 s = findPlayerSpawn();
        player.x = s.x;
        player.y = s.y;
        player.dir = 0;
        player.health = 100;
        player.score = 0;
        player.money = 1000;
        player.activeSlot = 1;

        player.ownedWeapons.clear();
        player.weaponSlots.clear();
        weaponStates.clear();

        giveWeapon("Pistol", 1, true);

        wave = 1;
        enemies.clear();
        pickups.clear();
        spawnWave();
    }

    private Point2 findPlayerSpawn() {
        for (int y = 1; y < mapH - 1; y++) {
            for (int x = 1; x < mapW - 1; x++) {
                double sx = x + 0.5;
                double sy = y + 0.5;
                if (!isWall(sx, sy) && canMove(sx, sy)) return new Point2(sx, sy);
            }
        }
        return new Point2(1.5, 1.5);
    }

    private void spawnWave() {
        enemies.clear();
        int count = config.getEnemyCount() + wave;
        for (int i = 0; i < count; i++) {
            Point2 p = randomOpenSpot();
            Enemy e = new Enemy();
            e.x = p.x;
            e.y = p.y;
            e.hp = 45 + wave * 8;
            e.maxHp = e.hp;
            e.speed = 0.9 + wave * 0.08;
            e.attackCd = 0.4 + rng.nextDouble() * 0.8;
            enemies.add(e);
        }
        pickups.add(new Pickup(randomOpenSpot(), PickupType.AMMO));
        pickups.add(new Pickup(randomOpenSpot(), PickupType.MED));
    }

    private Point2 randomOpenSpot() {
        for (int i = 0; i < 200; i++) {
            double x = 1.2 + rng.nextDouble() * (mapW - 2.4);
            double y = 1.2 + rng.nextDouble() * (mapH - 2.4);
            if (!isWall(x, y) && dist(player.x, player.y, x, y) > 4.0) return new Point2(x, y);
        }
        return new Point2(10.5, 10.5);
    }

    @Override
    public void run() {
        createBufferStrategy(2);
        BufferStrategy bs = getBufferStrategy();
        lastNanos = System.nanoTime();

        while (running) {
            long start = System.nanoTime();
            long now = System.nanoTime();
            double dt = Math.min(0.033, (now - lastNanos) / 1_000_000_000.0);
            lastNanos = now;

            if (!paused) update(dt);
            render(bs);

            if (config.vSync) Toolkit.getDefaultToolkit().sync();

            long elapsed = System.nanoTime() - start;
            applyFramePacing(elapsed);
            smoothedFps = smoothedFps * 0.9 + (1_000_000_000.0 / Math.max(1, elapsed)) * 0.1;
        }

        if ("Fullscreen".equals(config.displayMode) && fullscreenDevice != null) fullscreenDevice.setFullScreenWindow(null);
        frame.dispose();
        if (returnToLauncher) SwingUtilities.invokeLater(() -> new LauncherFrame().setVisible(true));
    }

    private void applyFramePacing(long elapsedNanos) {
        int cap = config.fpsCap;
        if (cap <= 0) {
            sleepNanos(1_000_000);
            return;
        }
        long target = (long) (1_000_000_000.0 / cap);
        long wait = target - elapsedNanos;
        if (wait > 0) sleepNanos(wait);
    }

    private void sleepNanos(long nanos) {
        try {
            Thread.sleep(nanos / 1_000_000, (int) (nanos % 1_000_000));
        } catch (InterruptedException ignored) {
        }
    }
    private void update(double dt) {
        if (player.health <= 0) return;

        WeaponState active = getActiveWeaponState();
        if (active != null) {
            if (active.shootCd > 0) active.shootCd -= dt;
            if (active.reloadCd > 0) {
                active.reloadCd -= dt;
                if (active.reloadCd <= 0) {
                    int need = active.def.magSize - active.ammoInMag;
                    int take = Math.min(need, active.reserveAmmo);
                    active.ammoInMag += take;
                    active.reserveAmmo -= take;
                }
            }
        }

        double step = (sprint ? 3.8 : 2.8) * dt;
        int f = (forward ? 1 : 0) - (back ? 1 : 0);
        int s = (right ? 1 : 0) - (left ? 1 : 0);
        double sin = Math.sin(player.dir);
        double cos = Math.cos(player.dir);

        double nx = player.x + (cos * f - sin * s) * step;
        double ny = player.y + (sin * f + cos * s) * step;

        if (canMove(nx, player.y)) player.x = nx;
        if (canMove(player.x, ny)) player.y = ny;

        updateEnemies(dt);
        collectPickups();

        boolean allDead = true;
        for (Enemy e : enemies) {
            if (e.alive) {
                allDead = false;
                break;
            }
        }

        if (allDead) {
            wave++;
            player.money += 300 + wave * 20;
            spawnWave();
        }
    }

    private void updateEnemies(double dt) {
        for (Enemy e : enemies) {
            if (!e.alive) continue;

            e.flash = Math.max(0, e.flash - dt);
            double dx = player.x - e.x;
            double dy = player.y - e.y;
            double d = Math.hypot(dx, dy);

            if (d > 0.7) {
                double vx = dx / d * e.speed * dt;
                double vy = dy / d * e.speed * dt;
                if (!isWall(e.x + vx, e.y)) e.x += vx;
                if (!isWall(e.x, e.y + vy)) e.y += vy;
            }

            e.attackCd -= dt;
            if (d < 0.95 && e.attackCd <= 0) {
                player.health -= (6 + wave);
                e.attackCd = 0.55;
            }
        }
    }

    private void collectPickups() {
        Iterator<Pickup> it = pickups.iterator();
        while (it.hasNext()) {
            Pickup p = it.next();
            if (dist(player.x, player.y, p.x, p.y) < 0.6) {
                if (p.type == PickupType.AMMO) {
                    for (WeaponState ws : weaponStates.values()) {
                        ws.reserveAmmo = Math.min(ws.def.maxReserve, ws.reserveAmmo + Math.max(8, ws.def.magSize));
                    }
                } else {
                    player.health = Math.min(100, player.health + 25);
                }
                it.remove();
            }
        }
    }

    private void render(BufferStrategy bs) {
        g2 = frameBuffer.createGraphics();

        if (config.motionBlur) {
            g2.drawImage(previousFrame, 0, 0, null);
            g2.setComposite(AlphaComposite.getInstance(AlphaComposite.SRC_OVER, 0.85f));
        }

        drawSkyFloor();
        double[] dists = drawWalls();
        drawSprites(dists);
        drawWeapon();
        drawHud();
        drawPausedOverlay();
        g2.dispose();

        Graphics2D prev = previousFrame.createGraphics();
        prev.drawImage(frameBuffer, 0, 0, null);
        prev.dispose();

        Graphics2D g = (Graphics2D) bs.getDrawGraphics();
        g.drawImage(frameBuffer, 0, 0, getWidth(), getHeight(), null);
        applyPost(g);
        g.dispose();
        bs.show();
    }

    private void applyPost(Graphics2D g) {
        int w = getWidth();
        int h = getHeight();

        if (config.brightness != 0) {
            int a = Math.min(90, Math.abs(config.brightness) * 2);
            g.setColor(config.brightness > 0 ? new Color(255, 255, 255, a) : new Color(0, 0, 0, a));
            g.fillRect(0, 0, w, h);
        }

        if (config.hdr) {
            g.setColor(new Color(255, 245, 210, 20));
            g.fillRect(0, 0, w, h);
        }
    }

    private void drawSkyFloor() {
        Color top = config.volumetricLighting ? new Color(14, 36, 74) : new Color(10, 24, 52);
        Color bot = config.globalIllumination ? new Color(35, 50, 76) : new Color(28, 36, 60);
        g2.setPaint(new GradientPaint(0, 0, top, 0, renderH / 2, bot));
        g2.fillRect(0, 0, renderW, renderH / 2);
        g2.setPaint(new GradientPaint(0, renderH / 2, new Color(25, 24, 24), 0, renderH, new Color(5, 5, 5)));
        g2.fillRect(0, renderH / 2, renderW, renderH / 2);
    }

    private double[] drawWalls() {
        int rays = config.getRayCount();
        double[] dists = new double[rays];
        double fov = Math.toRadians(config.fov);
        double rayW = (double) renderW / rays;
        int[] pixels = ((DataBufferInt) frameBuffer.getRaster().getDataBuffer()).getData();

        IntStream.range(0, rays).parallel().forEach(i -> {
            double ray = player.dir - fov / 2 + (i / (double) rays) * fov;
            RayHit hit = castRay(ray);
            double dist = hit.dist * Math.cos(ray - player.dir);
            dists[i] = dist;

            int wallH = (int) Math.min(renderH, (renderH * 0.92) / (dist + 0.0001));
            int yTop = (renderH - wallH) / 2;
            int yBottom = yTop + wallH;

            double frac = hit.vertical ? hit.hitY - Math.floor(hit.hitY) : hit.hitX - Math.floor(hit.hitX);
            int tx = clamp((int) (frac * (wallTexW - 1)), 0, wallTexW - 1);
            double cos = Math.cos(ray);
            double sin = Math.sin(ray);

            int xStart = clamp((int) (i * rayW), 0, renderW - 1);
            int xEnd = clamp((int) Math.ceil((i + 1) * rayW), xStart + 1, renderW);

            for (int x = xStart; x < xEnd; x++) {
                for (int y = yTop; y < yBottom; y++) {
                    if (y < 0 || y >= renderH) continue;
                    int ty = clamp((int) (((y - yTop) / (double) Math.max(1, wallH)) * (wallTexH - 1)), 0, wallTexH - 1);
                    int ti = ty * wallTexW + tx;
                    int base = wallTex[ti];
                    int disp = wallDisp != null && ti < wallDisp.length ? wallDisp[ti] : 128;
                    double shadeDist = Math.min(1.0, dist / (config.shadowDistance / 8.0));
                    double side = hit.vertical ? 0.84 : 1.0;
                    double pbr = config.rayTracing ? 1.12 : 1.0;
                    double rough = 0.9 + (disp / 255.0) * 0.25;
                    double light = (1.22 - shadeDist * 0.82) * side * pbr * rough;
                    pixels[y * renderW + x] = shade(base, light);
                }

                for (int y = Math.max(yBottom, renderH / 2); y < renderH; y++) {
                    double p = y - renderH / 2.0;
                    if (p <= 0.01) continue;
                    double rowDist = (0.5 * renderH) / p;
                    double wx = player.x + cos * rowDist;
                    double wy = player.y + sin * rowDist;
                    int fx = clamp((int) ((wx - Math.floor(wx)) * (floorTexW - 1)), 0, floorTexW - 1);
                    int fy = clamp((int) ((wy - Math.floor(wy)) * (floorTexH - 1)), 0, floorTexH - 1);
                    int fi = fy * floorTexW + fx;
                    int base = floorTex[fi];
                    int disp = floorDisp != null && fi < floorDisp.length ? floorDisp[fi] : 128;
                    double fall = Math.max(0.28, 1.15 - rowDist * 0.07);
                    double l = fall * (0.88 + (disp / 255.0) * 0.2);
                    pixels[y * renderW + x] = shade(base, l);
                }
            }
        });

        return dists;
    }

    private void drawSprites(double[] wallDists) {
        List<Sprite> sprites = new ArrayList<>();
        double fov = Math.toRadians(config.fov);

        for (Enemy e : enemies) {
            if (!e.alive) continue;
            double dx = e.x - player.x;
            double dy = e.y - player.y;
            double dist = Math.hypot(dx, dy);
            double a = norm(Math.atan2(dy, dx) - player.dir);
            if (Math.abs(a) < fov * 0.7) sprites.add(new Sprite(dist, a, e, null));
        }

        for (Pickup p : pickups) {
            double dx = p.x - player.x;
            double dy = p.y - player.y;
            double dist = Math.hypot(dx, dy);
            double a = norm(Math.atan2(dy, dx) - player.dir);
            if (Math.abs(a) < fov * 0.75) sprites.add(new Sprite(dist, a, null, p));
        }

        sprites.sort((a, b) -> Double.compare(b.dist, a.dist));
        int rays = wallDists.length;
        double rayW = (double) renderW / rays;

        for (Sprite s : sprites) {
            int size = (int) Math.min(renderH * 0.75, renderH / s.dist);
            int sx = (int) (((s.angle + fov / 2) / fov) * renderW - size / 2.0);
            int sy = renderH / 2 - size / 2;
            int centerRay = Math.max(0, Math.min(rays - 1, (int) ((sx + size / 2.0) / rayW)));
            if (s.dist > wallDists[centerRay] + 0.1) continue;

            if (s.enemy != null) {
                int flash = s.enemy.flash > 0 ? 235 : 95;
                g2.setColor(new Color(Math.min(255, flash + 20), flash / 2, (int) (flash * 0.7)));
                g2.fillRect(sx, sy, (int) (size * 0.8), size);
            } else {
                g2.setColor(s.pickup.type == PickupType.AMMO ? new Color(255, 216, 90) : new Color(100, 255, 180));
                g2.fillOval(sx + size / 6, sy + size / 3, size / 2, size / 2);
            }
        }
    }

    private void drawWeapon() {
        int w = renderW;
        int h = renderH;
        g2.setColor(new Color(45, 55, 70));
        g2.fillRect((int) (w * 0.42), (int) (h * 0.76), (int) (w * 0.16), (int) (h * 0.2));
        g2.setColor(new Color(95, 230, 255));
        g2.fillRect((int) (w * 0.488), (int) (h * 0.69), (int) (w * 0.03), (int) (h * 0.09));

        g2.setColor(Color.WHITE);
        int cx = w / 2;
        int cy = h / 2;
        g2.drawLine(cx - 10, cy, cx - 3, cy);
        g2.drawLine(cx + 3, cy, cx + 10, cy);
        g2.drawLine(cx, cy - 10, cx, cy - 3);
        g2.drawLine(cx, cy + 3, cx, cy + 10);
    }

    private void drawHud() {
        g2.setColor(new Color(0, 0, 0, 170));
        g2.fillRect(12, 10, 1080, 95);
        g2.setColor(Color.WHITE);
        g2.setFont(new Font("SansSerif", Font.BOLD, 18));

        WeaponState ws = getActiveWeaponState();
        String ammo = ws == null ? "-" : (ws.reloadCd > 0 ? "..." : ws.ammoInMag + " / " + ws.reserveAmmo);

        g2.drawString("HP: " + Math.max(0, player.health), 24, 34);
        g2.drawString("Ammo: " + ammo, 130, 34);
        g2.drawString("Score: " + player.score, 285, 34);
        g2.drawString("Wave: " + wave, 415, 34);
        g2.drawString("FPS: " + (int) smoothedFps, 505, 34);
        g2.drawString("Cash: $" + player.money, 610, 34);
        g2.drawString("Gun: " + activeWeaponName(), 760, 34);
        g2.drawString("Preset: " + config.overallPreset, 930, 34);
        g2.setFont(new Font("SansSerif", Font.PLAIN, 12));
        g2.drawString("CPU Cores: " + workerThreads, 930, 52);

        g2.setFont(new Font("SansSerif", Font.PLAIN, 14));
        g2.drawString("WASD | Auto mouse lock | LMB shoot | R reload | 1-5 equip | B shop | ESC settings", 24, 58);

        g2.setFont(new Font("Monospaced", Font.BOLD, 13));
        g2.drawString(slotLine(), 24, 82);
    }

    private String slotLine() {
        StringBuilder sb = new StringBuilder("Slots: ");
        for (int i = 1; i <= 5; i++) {
            String w = player.weaponSlots.get(i);
            if (w == null) w = "Empty";
            if (i == player.activeSlot) sb.append("[").append(i).append(":").append(w).append("] ");
            else sb.append(i).append(":").append(w).append(" ");
        }
        return sb.toString();
    }

    private void drawPausedOverlay() {
        if (!paused) return;
        g2.setColor(new Color(10, 10, 16, 120));
        g2.fillRect(0, 0, renderW, renderH);
        g2.setColor(new Color(240, 240, 255));
        g2.setFont(new Font("SansSerif", Font.BOLD, 34));
        g2.drawString("PAUSED", renderW / 2 - 75, renderH / 2);
    }
    private void fire() {
        if (paused || player.health <= 0) return;

        WeaponState ws = getActiveWeaponState();
        if (ws == null || ws.reloadCd > 0 || ws.shootCd > 0 || ws.ammoInMag <= 0) return;

        ws.ammoInMag--;
        ws.shootCd = 1.0 / ws.def.fireRate;

        for (int i = 0; i < ws.def.pellets; i++) {
            double ang = player.dir + (rng.nextDouble() - 0.5) * ws.def.spread * 2.0;
            Enemy enemy = traceEnemyHit(ang, ws.def.maxRange);
            if (enemy == null) continue;

            enemy.hp -= ws.def.damage;
            enemy.flash = 0.12;
            if (enemy.hp <= 0) {
                enemy.alive = false;
                player.score += 100;
                player.money += 250;
                if (rng.nextDouble() < 0.35) pickups.add(new Pickup(new Point2(enemy.x, enemy.y), rng.nextBoolean() ? PickupType.AMMO : PickupType.MED));
            } else {
                player.score += 10;
            }
        }
    }

    private Enemy traceEnemyHit(double angle, double maxRange) {
        double sin = Math.sin(angle);
        double cos = Math.cos(angle);
        double wallDist = castRay(angle).dist;

        Enemy best = null;
        double bestT = Double.MAX_VALUE;

        for (Enemy e : enemies) {
            if (!e.alive) continue;

            double dx = e.x - player.x;
            double dy = e.y - player.y;
            double t = dx * cos + dy * sin;
            if (t <= 0 || t > maxRange) continue;

            double perp = Math.abs(-sin * dx + cos * dy);
            if (perp > 0.26) continue;

            if (t < bestT && t <= wallDist + 0.1) {
                best = e;
                bestT = t;
            }
        }

        return best;
    }

    private void reload() {
        WeaponState ws = getActiveWeaponState();
        if (ws == null || ws.reloadCd > 0 || ws.ammoInMag == ws.def.magSize || ws.reserveAmmo <= 0) return;
        ws.reloadCd = ws.def.reloadSeconds;
    }

    private void openSettingsDialog() {
        if (menuOpen) return;
        menuOpen = true;
        paused = true;
        clearMovement();
        disableMouseLock();

        SwingUtilities.invokeLater(() -> {
            InGameSettingsDialog dialog = new InGameSettingsDialog(frame, config);
            dialog.setVisible(true);

            if (dialog.shouldReturnToLauncher()) {
                returnToLauncher = true;
                running = false;
            } else {
                if (dialog.shouldApplyAndResume() && dialog.getUpdatedConfig() != null) applyRuntimeConfig(dialog.getUpdatedConfig());
                paused = false;
                enableMouseLock();
                requestFocus();
            }
            menuOpen = false;
        });
    }

    private void openShopDialog() {
        if (menuOpen || player.health <= 0) return;
        menuOpen = true;
        paused = true;
        clearMovement();
        disableMouseLock();

        SwingUtilities.invokeLater(() -> {
            JDialog dlg = new JDialog(frame, "Armory Shop", true);
            dlg.setSize(560, 420);
            dlg.setLocationRelativeTo(frame);
            dlg.setLayout(new BorderLayout(8, 8));

            JLabel cash = new JLabel("Cash: $" + player.money);
            cash.setBorder(BorderFactory.createEmptyBorder(8, 8, 0, 8));
            dlg.add(cash, BorderLayout.NORTH);

            JPanel list = new JPanel(new GridLayout(0, 1, 6, 6));
            list.setBorder(BorderFactory.createEmptyBorder(8, 8, 8, 8));

            for (Map.Entry<String, WeaponDef> e : weaponDefs.entrySet()) {
                String name = e.getKey();
                WeaponDef def = e.getValue();
                JPanel row = new JPanel(new BorderLayout());
                row.add(new JLabel(name + "  DMG " + def.damage + "  RPM " + (int) (def.fireRate * 60) + "  Mag " + def.magSize + (def.price > 0 ? "  Price $" + def.price : "  Free")), BorderLayout.CENTER);

                JButton btn = new JButton(player.ownedWeapons.contains(name) ? "Equip" : "Buy");
                btn.addActionListener(ev -> {
                    if (!player.ownedWeapons.contains(name)) {
                        if (player.money >= def.price) {
                            player.money -= def.price;
                            giveWeapon(name, freeSlot(), true);
                            btn.setText("Equip");
                        }
                    } else {
                        int slot = weaponSlot(name);
                        if (slot > 0) player.activeSlot = slot;
                    }
                    cash.setText("Cash: $" + player.money);
                });
                row.add(btn, BorderLayout.EAST);
                list.add(row);
            }

            JButton close = new JButton("Close Shop");
            close.addActionListener(ev -> dlg.dispose());

            dlg.add(new JScrollPane(list), BorderLayout.CENTER);
            dlg.add(close, BorderLayout.SOUTH);
            dlg.setVisible(true);

            paused = false;
            menuOpen = false;
            enableMouseLock();
            requestFocus();
        });
    }

    private void clearMovement() {
        forward = false;
        back = false;
        left = false;
        right = false;
        sprint = false;
    }

    private void giveWeapon(String name, int slot, boolean select) {
        WeaponDef def = weaponDefs.get(name);
        if (def == null) return;

        if (!player.ownedWeapons.contains(name)) {
            player.ownedWeapons.add(name);
            weaponStates.put(name, new WeaponState(def));
        }

        if (slot < 1 || slot > 5) slot = freeSlot();
        player.weaponSlots.put(slot, name);
        if (select) player.activeSlot = slot;
    }

    private int freeSlot() {
        for (int i = 1; i <= 5; i++) if (!player.weaponSlots.containsKey(i)) return i;
        return 1;
    }

    private int weaponSlot(String name) {
        for (Map.Entry<Integer, String> e : player.weaponSlots.entrySet()) {
            if (name.equals(e.getValue())) return e.getKey();
        }
        return -1;
    }

    private String activeWeaponName() {
        return player.weaponSlots.getOrDefault(player.activeSlot, "None");
    }

    private WeaponState getActiveWeaponState() {
        String name = player.weaponSlots.get(player.activeSlot);
        return name == null ? null : weaponStates.get(name);
    }

    private RayHit castRay(double angle) {
        double sin = Math.sin(angle);
        double cos = Math.cos(angle);
        double max = config.getMaxRayDistance();
        double lastX = player.x;

        for (double d = 0; d < max; d += 0.02) {
            double x = player.x + cos * d;
            double y = player.y + sin * d;
            if (isWall(x, y)) {
                RayHit h = new RayHit();
                h.dist = d;
                h.hitX = x;
                h.hitY = y;
                h.vertical = (int) Math.floor(x) != (int) Math.floor(lastX);
                return h;
            }
            lastX = x;
        }

        RayHit h = new RayHit();
        h.dist = max;
        h.hitX = player.x + cos * max;
        h.hitY = player.y + sin * max;
        h.vertical = false;
        return h;
    }

    private boolean isWall(double x, double y) {
        int gx = (int) Math.floor(x);
        int gy = (int) Math.floor(y);
        if (gx < 0 || gy < 0 || gx >= mapW || gy >= mapH) return true;
        return map[gy].charAt(gx) == '1';
    }

    private boolean canMove(double x, double y) {
        double r = 0.22;
        return !isWall(x - r, y - r) && !isWall(x + r, y - r) && !isWall(x - r, y + r) && !isWall(x + r, y + r);
    }

    private int shade(int rgb, double light) {
        int r = clamp((int) (((rgb >> 16) & 255) * light), 0, 255);
        int g = clamp((int) (((rgb >> 8) & 255) * light), 0, 255);
        int b = clamp((int) ((rgb & 255) * light), 0, 255);
        return (r << 16) | (g << 8) | b;
    }

    private static int clamp(int v, int min, int max) {
        return Math.max(min, Math.min(max, v));
    }

    private static double dist(double x1, double y1, double x2, double y2) {
        return Math.hypot(x1 - x2, y1 - y2);
    }

    private static double norm(double a) {
        while (a > Math.PI) a -= Math.PI * 2;
        while (a < -Math.PI) a += Math.PI * 2;
        return a;
    }

    @Override
    public void keyPressed(KeyEvent e) {
        switch (e.getKeyCode()) {
            case KeyEvent.VK_W -> forward = true;
            case KeyEvent.VK_S -> back = true;
            case KeyEvent.VK_A -> left = true;
            case KeyEvent.VK_D -> right = true;
            case KeyEvent.VK_SHIFT -> sprint = true;
            case KeyEvent.VK_R -> reload();
            case KeyEvent.VK_B -> openShopDialog();
            case KeyEvent.VK_ESCAPE -> openSettingsDialog();
            case KeyEvent.VK_1 -> selectSlot(1);
            case KeyEvent.VK_2 -> selectSlot(2);
            case KeyEvent.VK_3 -> selectSlot(3);
            case KeyEvent.VK_4 -> selectSlot(4);
            case KeyEvent.VK_5 -> selectSlot(5);
            default -> {
            }
        }
    }

    private void selectSlot(int slot) {
        if (player.weaponSlots.containsKey(slot)) player.activeSlot = slot;
    }

    @Override
    public void keyReleased(KeyEvent e) {
        switch (e.getKeyCode()) {
            case KeyEvent.VK_W -> forward = false;
            case KeyEvent.VK_S -> back = false;
            case KeyEvent.VK_A -> left = false;
            case KeyEvent.VK_D -> right = false;
            case KeyEvent.VK_SHIFT -> sprint = false;
            default -> {
            }
        }
    }

    @Override
    public void mouseMoved(MouseEvent e) {
        if (paused || !lockMouse) return;
        if (ignoreMouseEvent) {
            ignoreMouseEvent = false;
            return;
        }
        Point c = getScreenCenter();
        int dx = e.getXOnScreen() - c.x;
        if (dx != 0) player.dir += dx * 0.0032;
        recenterMouse();
    }

    @Override
    public void mouseDragged(MouseEvent e) {
        mouseMoved(e);
    }

    @Override
    public void mousePressed(MouseEvent e) {
        if (e.getButton() == MouseEvent.BUTTON1) fire();
    }

    @Override
    public void keyTyped(KeyEvent e) {}

    @Override
    public void mouseClicked(MouseEvent e) {}

    @Override
    public void mouseReleased(MouseEvent e) {}

    @Override
    public void mouseEntered(MouseEvent e) {}

    @Override
    public void mouseExited(MouseEvent e) {}

    private static class Player {
        double x;
        double y;
        double dir;
        int health;
        int score;
        int money;
        int activeSlot;
        List<String> ownedWeapons = new ArrayList<>();
        Map<Integer, String> weaponSlots = new HashMap<>();
    }

    private static class WeaponDef {
        String name;
        int damage;
        double fireRate;
        int magSize;
        int maxReserve;
        double reloadSeconds;
        double spread;
        int pellets;
        int price;
        double maxRange;

        WeaponDef(String name, int damage, double fireRate, int magSize, int maxReserve, double reloadSeconds, double spread, int pellets, int price) {
            this.name = name;
            this.damage = damage;
            this.fireRate = fireRate;
            this.magSize = magSize;
            this.maxReserve = maxReserve;
            this.reloadSeconds = reloadSeconds;
            this.spread = spread;
            this.pellets = pellets;
            this.price = price;
            this.maxRange = 18.0;
        }
    }

    private static class WeaponState {
        WeaponDef def;
        int ammoInMag;
        int reserveAmmo;
        double shootCd;
        double reloadCd;

        WeaponState(WeaponDef def) {
            this.def = def;
            this.ammoInMag = def.magSize;
            this.reserveAmmo = def.maxReserve / 2;
            this.shootCd = 0;
            this.reloadCd = 0;
        }
    }

    private static class Enemy {
        double x;
        double y;
        int hp;
        int maxHp;
        double speed;
        double attackCd;
        boolean alive = true;
        double flash;
    }

    private static class Point2 {
        double x;
        double y;

        Point2(double x, double y) {
            this.x = x;
            this.y = y;
        }
    }

    private enum PickupType { AMMO, MED }

    private static class Pickup {
        double x;
        double y;
        PickupType type;

        Pickup(Point2 p, PickupType type) {
            this.x = p.x;
            this.y = p.y;
            this.type = type;
        }
    }

    private static class Sprite {
        double dist;
        double angle;
        Enemy enemy;
        Pickup pickup;

        Sprite(double dist, double angle, Enemy enemy, Pickup pickup) {
            this.dist = dist;
            this.angle = angle;
            this.enemy = enemy;
            this.pickup = pickup;
        }
    }

    private static class RayHit {
        double dist;
        double hitX;
        double hitY;
        boolean vertical;
    }
}




