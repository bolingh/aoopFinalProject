import pygame
import World as ecosim

pygame.init()
sim = ecosim.World()
WIDTH, HEIGHT = sim.get_width(), sim.get_height()
screen = pygame.display.set_mode((WIDTH, HEIGHT))
pygame.display.set_caption("Ecosystem")
clock = pygame.time.Clock()

# color definition：plant=0(green), sheep=1(blue), wolf=2(red), bear=3(purple)
COLORS = {
    0: (46, 204, 113),
    1: (52, 152, 219),
    2: (231, 76, 60),
    3: (155, 89, 182)
}

# font definition
pygame.font.init()
font = pygame.font.SysFont("Arial", 18, bold=True)

running = True
paused = False
extinct = False
while running:
    for event in pygame.event.get():
        if event.type == pygame.QUIT:
            running = False
        elif event.type == pygame.KEYDOWN:
            if event.key == pygame.K_r:
                sim = ecosim.World()
                paused = False
                extinct = False
            elif not extinct and event.key == pygame.K_SPACE:
                paused = not paused

    # 1. 叫 C++ 計算下一幀
    if not paused and not extinct:
        sim.step()

    # 2. 向 C++ 要這一幀的繪圖資料
    entities = sim.get_render_entities()
    counts = sim.get_counts()
    extinct = sum(counts[1:]) == 0

    # 3. 畫面更新
    screen.fill((30, 30, 30))
    for e in entities:
        pygame.draw.circle(screen, COLORS[e.type], (int(e.x), int(e.y)), int(e.radius))
    
    sheep_stats = sim.get_sheep_stats()

    info_texts = [
        (f"Plants : {counts[0]}", (46, 204, 113)),
        (f"Sheep  : {counts[1]}", (52, 152, 219)),
        (f"Wolf   : {counts[2]}", (231, 76, 60)),
        (f"Bear   : {counts[3]}", (155, 89, 182)),
        (f"Max sheep Gen: {int(sheep_stats['max_gen'])}", (255, 255, 255)),
        (f"Avg sheep Speed: {sheep_stats['avg_sheep_speed']:.2f}", (241, 196, 15)),
    ]

    overlay = pygame.Surface((200, 150))
    overlay.set_alpha(180)
    overlay.fill((0, 0, 0))
    screen.blit(overlay, (10, 10))

    for idx, (text, color) in enumerate(info_texts):
        txt_surf = font.render(text, True, color)
        screen.blit(txt_surf, (20, 15 + idx * 24))

    if paused:
        pause_text = font.render("PAUSED - Press SPACE to resume", True, (255, 255, 255))
        screen.blit(pause_text, (WIDTH // 2 - pause_text.get_width() // 2, HEIGHT // 2))
    elif extinct:
        extinct_text = font.render("All animals are dead - Press R to restart", True, (255, 255, 255))
        screen.blit(extinct_text, (WIDTH // 2 - extinct_text.get_width() // 2, HEIGHT // 2))

    pygame.display.flip()
    clock.tick(60)

pygame.quit()