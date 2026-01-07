# Draw neural circuit diagram

# import libraries
import pygame
import time
# import numpy as np
from PIL import Image

# Create colour tuple for the circle
neuron_colour = (1, 85, 162)
bladder_colour = (128, 41, 144)
flash_colour = (227, 232, 28)
exc_col = (0, 154, 211)
inh_col = (190, 30, 35)
display_colour = (255, 255, 255)
radius = 50

# draw the circle
def draw_circle(x, y, radius, colour):
    pygame.draw.circle(gameDisplay, colour, (x, y), radius)

# draw text on circle
def draw_text(x, y, text, font_size=36):
    font = pygame.font.Font(None, font_size)
    text = font.render(text, True, (255, 255, 255))
    gameDisplay.blit(text, (x - 25, y - 10))

# draw neuron
def draw_neuron(idx, coord, neuron_names, radius, neuron_colour, bladder_colour):
    if neuron_names[idx] == "Bladder":
        draw_circle(coord[0], coord[1], radius, bladder_colour)
        draw_text(coord[0], coord[1], neuron_names[idx], 24)
    else:
        draw_circle(coord[0], coord[1], radius, neuron_colour)
        draw_text(coord[0], coord[1], neuron_names[idx])

def draw_arrow(
        surface: pygame.Surface,
        start: pygame.Vector2,
        end: pygame.Vector2,
        color: pygame.Color,
        body_width: int = 2,
        head_width: int = 6,
        head_height: int = 4,
    ):
    """Draw an arrow between start and end with the arrow head at the end.

    Args:
        surface (pygame.Surface): The surface to draw on
        start (pygame.Vector2): Start position
        end (pygame.Vector2): End position
        color (pygame.Color): Color of the arrow
        body_width (int, optional): Defaults to 2.
        head_width (int, optional): Defaults to 4.
        head_height (float, optional): Defaults to 2.
    """
    arrow = start - end
    angle = arrow.angle_to(pygame.Vector2(0, -1))
    body_length = arrow.length() - head_height

    # Create the triangle head around the origin
    head_verts = [
        pygame.Vector2(0, head_height / 2),  # Center
        pygame.Vector2(head_width / 2, -head_height / 2),  # Bottomright
        pygame.Vector2(-head_width / 2, -head_height / 2),  # Bottomleft
    ]
    # Rotate and translate the head into place
    translation = pygame.Vector2(0, arrow.length() - (head_height / 2)).rotate(-angle)
    for i in range(len(head_verts)):
        head_verts[i].rotate_ip(-angle)
        head_verts[i] += translation
        head_verts[i] += start

    pygame.draw.polygon(surface, color, head_verts)

    # Stop weird shapes when the arrow is shorter than arrow head
    if arrow.length() >= head_height:
        # Calculate the body rect, rotate and translate into place
        body_verts = [
            pygame.Vector2(-body_width / 2, body_length / 2),  # Topleft
            pygame.Vector2(body_width / 2, body_length / 2),  # Topright
            pygame.Vector2(body_width / 2, -body_length / 2),  # Bottomright
            pygame.Vector2(-body_width / 2, -body_length / 2),  # Bottomleft
        ]
        translation = pygame.Vector2(0, body_length / 2).rotate(-angle)
        for i in range(len(body_verts)):
            body_verts[i].rotate_ip(-angle)
            body_verts[i] += translation
            body_verts[i] += start

        pygame.draw.polygon(surface, color, body_verts)

# define x and y coordinates for each neuron
pud_x = 100
pud_y = 150

pel_x = pud_x + 600
pel_y = pud_y + 200

ind_x = pud_x + 400
ind_y = pud_y + 50

inm_minus_x = pud_x + 100
inm_minus_y = pud_y + 100

inm_plus_x = pud_x + 100
inm_plus_y = pud_y + 225

pmc_x = pud_x + 600
pmc_y = pud_y - 50

fb_x = pud_x + 400
fb_y = pud_y + 200

spn_x = pud_x + 300
spn_y = pud_y + 125

bladder_x = pud_x + 450 #500
bladder_y = pud_y + 350

neuron_coords = [(pud_x, pud_y), (pel_x, pel_y), (ind_x, ind_y), (inm_minus_x, inm_minus_y), (inm_plus_x, inm_plus_y), (pmc_x, pmc_y), (fb_x, fb_y), (spn_x, spn_y), (bladder_x, bladder_y)]
neuron_names = ["PUD", "PEL", "IND", "INM-", "INM+", "PMC", "FB", "SPN", "Bladder"]

# initialise pygame
pygame.init()

# set up display
display_width = 800
display_height = 600

gameDisplay = pygame.display.set_mode((display_width, display_height))

# set display title
pygame.display.set_caption("Neural Circuit Diagram")

# fill display with white
gameDisplay.fill(display_colour)

# running = True
# Capture frames
frames = []
# while running:

# draw the neurons
for idx, coord in enumerate(neuron_coords):
    draw_neuron(idx, coord, neuron_names, radius, neuron_colour, bladder_colour)

# draw the connections
pud_ind_start = pygame.Vector2(pud_x + radius, pud_y)
pud_ind_end = pygame.Vector2(ind_x - radius, ind_y)
pud_inm_minus_start = pygame.Vector2(pud_x + radius*0.7, pud_y + radius*0.7)
pud_inm_minus_end = pygame.Vector2(inm_minus_x - radius*0.7, inm_minus_y - radius*0.7)
pud_inm_plus_start = pygame.Vector2(pud_x, pud_y + radius)
pud_inm_plus_end = pygame.Vector2(inm_plus_x - radius, inm_plus_y)
ind_spn_start = pygame.Vector2(ind_x - radius*0.7, ind_y + radius*0.7)
ind_spn_end = pygame.Vector2(spn_x + radius*0.9, spn_y - radius*0.4)
inm_minus_spn_start = pygame.Vector2(inm_minus_x + radius, inm_minus_y)
inm_minus_spn_end = pygame.Vector2(spn_x - radius, spn_y)
inm_plus_spn_start = pygame.Vector2(inm_plus_x + radius, inm_plus_y)
inm_plus_spn_end = pygame.Vector2(spn_x - radius*0.7, spn_y + radius*0.7)
spn_fb_start = pygame.Vector2(spn_x + radius*0.9, spn_y + radius*0.35)
spn_fb_end = pygame.Vector2(fb_x - radius*0.7, fb_y - radius*0.7)
spn_bladder_start = pygame.Vector2(spn_x, spn_y + radius)
spn_bladder_end = pygame.Vector2(bladder_x - radius, bladder_y)
fb_ind_start = pygame.Vector2(fb_x, fb_y - radius)
fb_ind_end = pygame.Vector2(ind_x, ind_y + radius)
pel_ind_start = pygame.Vector2(pel_x - radius*0.7, pel_y - radius*0.7)
pel_ind_end = pygame.Vector2(ind_x + radius*0.7, ind_y + radius*0.7)
pel_pmc_start = pygame.Vector2(pel_x, pel_y - radius)
pel_pmc_end = pygame.Vector2(pmc_x, pmc_y + radius)
pmc_ind_start = pygame.Vector2(pmc_x - radius, pmc_y)
pmc_ind_end = pygame.Vector2(ind_x + radius*0.7, ind_y - radius*0.7)
bladder_pel_start = pygame.Vector2(bladder_x + radius*0.7, bladder_y - radius*0.7)
bladder_pel_end = pygame.Vector2(pel_x - radius*0.7, pel_y + radius*0.7)

# make len(neurons) x len(neurons) matrix of all arrow coordinates for each connection
connections = [[0 for i in range(len(neuron_names))] for j in range(len(neuron_names))]
connections[0][2] = (pud_ind_start, pud_ind_end)
connections[0][3] = (pud_inm_minus_start, pud_inm_minus_end)
connections[0][4] = (pud_inm_plus_start, pud_inm_plus_end)
connections[2][7] = (ind_spn_start, ind_spn_end)
connections[3][7] = (inm_minus_spn_start, inm_minus_spn_end)
connections[4][7] = (inm_plus_spn_start, inm_plus_spn_end)
connections[7][6] = (spn_fb_start, spn_fb_end)
connections[7][8] = (spn_bladder_start, spn_bladder_end)
connections[6][2] = (fb_ind_start, fb_ind_end)
connections[1][2] = (pel_ind_start, pel_ind_end)
connections[1][5] = (pel_pmc_start, pel_pmc_end)
connections[5][2] = (pmc_ind_start, pmc_ind_end)
connections[8][1] = (bladder_pel_start, bladder_pel_end)

draw_arrow(gameDisplay, pud_ind_start, pud_ind_end, exc_col) # pud -> ind
draw_arrow(gameDisplay, pud_inm_minus_start, pud_inm_minus_end, exc_col) # pud -> inm-
draw_arrow(gameDisplay, pud_inm_plus_start, pud_inm_plus_end, exc_col) # pud -> inm+
draw_arrow(gameDisplay, ind_spn_start, ind_spn_end, exc_col) # ind -> spn
draw_arrow(gameDisplay, inm_minus_spn_start, inm_minus_spn_end, inh_col) # inm- -> spn
draw_arrow(gameDisplay, inm_plus_spn_start, inm_plus_spn_end, exc_col) # inm+ -> spn
draw_arrow(gameDisplay, spn_fb_start, spn_fb_end, exc_col) # spn -> fb
draw_arrow(gameDisplay, spn_bladder_start, spn_bladder_end, exc_col) # spn -> bladder
draw_arrow(gameDisplay, fb_ind_start, fb_ind_end, inh_col) # fb -> ind
draw_arrow(gameDisplay, pel_ind_start, pel_ind_end, exc_col) # pel -> ind
draw_arrow(gameDisplay, pel_pmc_start, pel_pmc_end, exc_col) # pel -> pmc
draw_arrow(gameDisplay, pmc_ind_start, pmc_ind_end, exc_col) # pmc -> ind
draw_arrow(gameDisplay, bladder_pel_start, bladder_pel_end, exc_col) # bladder -> pel

# update the display
pygame.display.update()
frame_surface = pygame.display.get_surface()
frame_string = pygame.image.tostring(frame_surface, 'RGB')
image = Image.frombytes("RGB", gameDisplay.get_size(), frame_string)
frames.append(image)

# wait for 5 seconds
time.sleep(2)

# define pathway for neural signal to travel
# ["PUD", "PEL", "IND", "INM-", "INM+", "PMC", "FB", "SPN", "Bladder"]
pathway1 = [8, 1, (5, 2), (2, 7), (8, 6)]
# pathway_rep = [(8, 6), (2, 1), (5, 2), (2, 7), (8, 6)] # without pudendal
pathway_rep = [(8, 6), (2, 1, 0), (5, 2, 3, 4), (2, 7), (8, 6)] # with pudendal

first_run_len = len(pathway1)
first_run = True

# flash a circle
i = 0
n_frames = 15
running = True
while running == True:
    for event in pygame.event.get():
        if event.type == pygame.QUIT:
            running = False
    # check if pathway[i] is a tuple or integer
    if first_run == True:
        if isinstance(pathway1[i], int):
            idx = pathway1[i]
            coord = neuron_coords[idx]
            draw_neuron(idx, coord, neuron_names, radius, flash_colour, flash_colour)

        else:
            for idx in pathway1[i]:
                coord = neuron_coords[idx]
                draw_neuron(idx, coord, neuron_names, radius, flash_colour, flash_colour)
    else:
        if isinstance(pathway_rep[i], int):
            idx = pathway_rep[i]
            coord = neuron_coords[idx]
            draw_neuron(idx, coord, neuron_names, radius, flash_colour, flash_colour)

        else:
            for idx in pathway_rep[i]:
                coord = neuron_coords[idx]
                draw_neuron(idx, coord, neuron_names, radius, flash_colour, flash_colour)

    pygame.display.update()
    frame_surface = pygame.display.get_surface()
    frame_string = pygame.image.tostring(frame_surface, 'RGB')
    image = Image.frombytes("RGB", gameDisplay.get_size(), frame_string)
    frames.append(image)

    # wait
    time.sleep(2)

    # highlight the arrow
    if first_run == True:
        if isinstance(pathway1[i], int):
            m = pathway1[i]
            if isinstance(pathway1[i+1], int):
                n = pathway1[i+1]
                draw_arrow(gameDisplay, connections[m][n][0], connections[m][n][1], flash_colour)
            else:
                for n in pathway1[i+1]:
                    draw_arrow(gameDisplay, connections[m][n][0], connections[m][n][1], flash_colour)

        else:
            for m in pathway1[i]:
                if isinstance(pathway1[i+1], int):
                    n = pathway1[i+1]
                    draw_arrow(gameDisplay, connections[m][n][0], connections[m][n][1], flash_colour)
                else:
                    for n in pathway1[i+1]:
                        if not isinstance(connections[m][n], int):
                            draw_arrow(gameDisplay, connections[m][n][0], connections[m][n][1], flash_colour)
    else:
        if isinstance(pathway_rep[i], int):
            m = pathway_rep[i]
            if isinstance(pathway_rep[i+1], int):
                n = pathway_rep[i+1]
                draw_arrow(gameDisplay, connections[m][n][0], connections[m][n][1], flash_colour)
            else:
                for n in pathway_rep[i+1]:
                    draw_arrow(gameDisplay, connections[m][n][0], connections[m][n][1], flash_colour)

        else:
            for m in pathway_rep[i]:
                if isinstance(pathway_rep[i+1], int):
                    n = pathway_rep[i+1]
                    draw_arrow(gameDisplay, connections[m][n][0], connections[m][n][1], flash_colour)
                else:
                    for n in pathway_rep[i+1]:
                        if not isinstance(connections[m][n], int):
                            draw_arrow(gameDisplay, connections[m][n][0], connections[m][n][1], flash_colour)

    # draw the neurons
    for idx, coord in enumerate(neuron_coords):
        draw_neuron(idx, coord, neuron_names, radius, neuron_colour, bladder_colour)

    pygame.display.update()
    frame_surface = pygame.display.get_surface()
    frame_string = pygame.image.tostring(frame_surface, 'RGB')
    image = Image.frombytes("RGB", gameDisplay.get_size(), frame_string)
    frames.append(image)
    
    time.sleep(2)

    draw_arrow(gameDisplay, pud_ind_start, pud_ind_end, exc_col) # pud -> ind
    draw_arrow(gameDisplay, pud_inm_minus_start, pud_inm_minus_end, exc_col) # pud -> inm-
    draw_arrow(gameDisplay, pud_inm_plus_start, pud_inm_plus_end, exc_col) # pud -> inm+
    draw_arrow(gameDisplay, ind_spn_start, ind_spn_end, exc_col) # ind -> spn
    draw_arrow(gameDisplay, inm_minus_spn_start, inm_minus_spn_end, inh_col) # inm- -> spn
    draw_arrow(gameDisplay, inm_plus_spn_start, inm_plus_spn_end, exc_col) # inm+ -> spn
    draw_arrow(gameDisplay, spn_fb_start, spn_fb_end, exc_col) # spn -> fb
    draw_arrow(gameDisplay, spn_bladder_start, spn_bladder_end, exc_col) # spn -> bladder
    draw_arrow(gameDisplay, fb_ind_start, fb_ind_end, inh_col) # fb -> ind
    draw_arrow(gameDisplay, pel_ind_start, pel_ind_end, exc_col) # pel -> ind
    draw_arrow(gameDisplay, pel_pmc_start, pel_pmc_end, exc_col) # pel -> pmc
    draw_arrow(gameDisplay, pmc_ind_start, pmc_ind_end, exc_col) # pmc -> ind
    draw_arrow(gameDisplay, bladder_pel_start, bladder_pel_end, exc_col) # bladder -> pel

    pygame.display.update()
    # frame_surface = pygame.display.get_surface()
    # frame_string = pygame.image.tostring(frame_surface, 'RGB')
    # image = Image.frombytes("RGB", gameDisplay.get_size(), frame_string)
    # frames.append(image)
    
    i += 1
    if first_run_len == i + 1:
        first_run = False
        i = 0
    
    pygame.display.flip()
    # clock.tick(FPS)
    # Used here to limit the size of the GIF, not necessary for normal usage.
    n_frames -= 1
    if n_frames == 0:
        break

# Set frame rate (fps)
# fps = 1500  # Change to desired fps
# duration_per_frame = int(20000 / fps)  # Duration in milliseconds

# Save frames as a GIF with the specified frame rate
frames[0].save("animation.gif", save_all=True, append_images=frames[1:], duration=1250, loop=0)

pygame.quit()