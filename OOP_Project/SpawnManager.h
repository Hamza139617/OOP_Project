#pragma once
#include "Enemy.h"
#include "Vehicle.h"
#include "InteractableObject.h"
#include "LevelManager.h"
#include <cstdlib>

// for the spawning is the main purpso

class SpawnManager {

private:

	EntityManager* em;
	Level* lvl;

	int randRange(int lo, int hi) {
		if (lo >= hi) return lo;
		return lo + rand() % (hi - lo + 1);
	}

	int spawnY(int col, int entityH) {

		if (!lvl || !lvl->terrainHeight) return 200;
		if (col < 0) col = 0;
		if (col >= lvl->width) col = lvl->width - 1;
		int y = (int)lvl->terrainHeight[col] - entityH;
		if (y < 0) y = 0;
		return y;

	}

	int clampCol(int col) {

		if (!lvl) return 0;
		if (col < 0) return 0;
		if (col >= lvl->width) return lvl->width - 2;
		return col;

	}

	void evenPositions(int colStart, int colEnd, int count, int* outCols) {

		if (count <= 0 || !outCols) return;
		if (colEnd <= colStart) colEnd = colStart + count * 6;

		int range = colEnd - colStart;
		int step = range / (count + 1);
		if (step < 4) step = 4;

		for (int i = 0; i < count; i++) {
			outCols[i] = colStart + step * (i + 1);
			if (outCols[i] >= colEnd) outCols[i] = colEnd - 2;
		}

	}

	void spawnRebelBatch(int col) {

		int n = randRange(2, 4);

		for (int i = 0; i < n; i++) {

			int c = clampCol(col + i * 3);
			rebelSoldier* r = new rebelSoldier();
			r->setPos(c * BLOCK_SIZE, spawnY(c, 80));
			em->add(r);

		}

	}

	void spawnShieldedBatch(int col) {

		int n = randRange(1, 2);

		for (int i = 0; i < n; i++) {

			int c = clampCol(col + i * 3);
			shieldedSoldier* s = new shieldedSoldier();
			s->setPos(c * BLOCK_SIZE, spawnY(c, 80));
			em->add(s);

		}

	}


	void spawnBazookaBatch(int col) {

		int n = randRange(1, 2);

		for (int i = 0; i < n; i++) {

			int c = clampCol(col + i * 3);
			bazookaSoldier* s = new bazookaSoldier();
			s->setPos(c * BLOCK_SIZE, spawnY(c, 80));
			em->add(s);

		}

	}


	void spawnMummBatch(int col) {

		int c = clampCol(col);
		Mummy* m = new Mummy();
		m->setPos(c * BLOCK_SIZE, spawnY(c, 80));
		em->add(m);

	}



	void spawnZombieBatch(int col) {

		int n = randRange(3, 5);

		for (int i = 0; i < n; i++) {

			int c = clampCol(col + i * 3);
			Zombie* z = new Zombie();
			z->setPos(c * BLOCK_SIZE, spawnY(c, 80));
			em->add(z);

		}

	}


	void spawnMartianBatch(int col) {

		int c = clampCol(col);

		Martian* mar = new Martian();
		mar->setPos(c * BLOCK_SIZE, spawnY(c, 80));
		em->add(mar);

	}

	void spawnPOW(int col) {
		int c = clampCol(col);
		Pow* p = new Pow;
		p->setPos(c * BLOCK_SIZE, spawnY(c, 60));
	}


	void spawnBradley(int col) {
		int c = clampCol(col);
		Bradley* b = new Bradley();
		b->setPos(c * BLOCK_SIZE, spawnY(c, 130));
		b->setActive(true);
		em->add(b);
	}

	void placeRebels(int colStart, int colEnd, int batches) {

		int cols[10];
		evenPositions(colStart, colEnd, batches, cols);
		for (int i = 0; i < batches; i++)
			spawnRebelBatch(cols[i]);

	}


	void placeShielded(int colStart, int colEnd, int batches) {

		int cols[10];
		evenPositions(colStart, colEnd, batches, cols);
		for (int i = 0; i < batches; i++)
			spawnShieldedBatch(cols[i]);

	}


	void placeBazooka(int colStart, int colEnd, int batches) {

		int cols[10];
		evenPositions(colStart, colEnd, batches, cols);
		for (int i = 0; i < batches; i++)
			spawnBazookaBatch(cols[i]);

	}


	void placeMummies(int colStart, int colEnd, int batches) {

		int cols[10];
		evenPositions(colStart, colEnd, batches, cols);
		for (int i = 0; i < batches; i++)
			spawnMummBatch(cols[i]);

	}

	void placeZombies(int colStart, int colEnd, int batches) {

		int cols[10];
		evenPositions(colStart, colEnd, batches, cols);
		for (int i = 0; i < batches; i++)
			spawnZombieBatch(cols[i]);

	}

	void placeMartians(int colStart, int colEnd, int batches) {

		int cols[10];
		evenPositions(colStart, colEnd, batches, cols);
		for (int i = 0; i < batches; i++)
			spawnMartianBatch(cols[i]);

	}


	void placePOWs(int colStart, int colEnd, int batches) {

		int cols[10];
		evenPositions(colStart, colEnd, batches, cols);
		for (int i = 0; i < batches; i++)
			spawnPOW(cols[i]);

	}


	void placeBradleys(int colStart, int colEnd, int batches) {

		int cols[5];
		evenPositions(colStart, colEnd, batches, cols);
		for (int i = 0; i < batches; i++)
			spawnBradley(cols[i]);

	}

	int aquaticZombieBatches(int lvlIdx) {
		if (lvlIdx == 0) return 2;
		if (lvlIdx == 1) return 3;
		return 4;
	}


	void placePOWsForLevel(int lvlIdx) {

		int ae = lvl->aerialEnd;
		int pe = lvl->plainsEnd;
		int tw = lvl->width;
		int ppb = lvl->powPerBiome;

		if (lvlIdx == 1) {
			placePOWs(0, ae, 1);
			placePOWs(ae, pe, 2);
			placePOWs(pe, tw, 1);

		}
		else {

			placePOWs(0, ae, ppb);
			placePOWs(ae, pe, ppb);
			placePOWs(pe, tw, ppb);
		}


	}

	void placeSupply() {

		int ae = lvl->aerialEnd;
		int pe = lvl->plainsEnd;
		int tw = lvl->width;

		int c1 = ae / 2;
		int c2 = ae + (pe - ae) / 2;
		int c3 = pe + (tw - pe) / 2;


		InteractableObject* s1 = new Supply(clampCol(c1) * BLOCK_SIZE, spawnY(c1, 40));
		InteractableObject* s2 = new Supply(clampCol(c2) * BLOCK_SIZE, spawnY(c2, 40));
		InteractableObject* s3 = new Supply(clampCol(c3) * BLOCK_SIZE, spawnY(c3, 40));


		em->add(s1);
		em->add(s2);
		em->add(s3);

	}

public:

	SpawnManager() : em(nullptr), lvl(nullptr) {



	}

	void init(EntityManager* entityManager, Level* level) {
		em = entityManager;
		lvl = level;
	}


	void populate(int lvlIdx) {

		if (!em || !lvl || lvl->isBossLvl)return;

		int ae = lvl->aerialEnd;
		int pe = lvl->plainsEnd;
		int tw = lvl->width;
		int ib = lvl->infantryBatches;
		int ub = lvl->undeadBatches;
		int alb = lvl->alienBatches;
		int bc = lvl->bradleyCount;

		placeRebels(0, tw, ib);
		placeShielded(0, tw, ib);
		placeBazooka(0, tw, ib);

		placeMartians(0, ae, alb);

		placeMummies(ae, pe, ub);
		placeZombies(ae, pe, ub);

		placeZombies(pe, tw, aquaticZombieBatches(lvlIdx));

		if (bc > 0)
			placeBradleys(ae, pe, bc);

		placePOWsForLevel(lvlIdx);

		placeSupply();

	}




};