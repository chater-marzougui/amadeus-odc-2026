using System;
using System.IO;
using System.Collections.Generic;
using System.Linq;

namespace Amadeus
{
	class Referee
	{
		public static void Main (string[] args)
		{
			List<string> maps = new List<string> ();
			foreach (FileInfo fi in new DirectoryInfo("./replays/Amadeus/cleaned").GetFiles()) { // list of about 250 real maps that I downloaded
				maps.Add (File.ReadAllText (fi.FullName));
			}

			int seed = -1;
			while (true) {
				string[] lineParts = Console.ReadLine ().Split ();
				if (lineParts [0] == "###Seed")
					seed = int.Parse (lineParts [1]);
				else if (lineParts [0] == "###Start") {
					Board board = new Board (maps, seed);

					while (board.Play ()) {
						board.Tick ();
					}
					board.DeclareWinner ();
				}
			}

		}
	}

	class Board
	{
		private string init = "";
		public List<Node> nodes = new List<Node> ();

		public Board (List<string> maps, int seed)
		{
			Random random = new Random ();
			if (seed >= 0)
				random = new Random (seed);
			string map = maps [random.Next (maps.Count)];
			string[] lines = map.Split ('\n');
			int nodeCount = int.Parse (lines [0]);
			int links = int.Parse (lines [1]);
			init += nodeCount + " " + links + "\n";
			for (int i = 0; i < nodeCount; i++) {
				nodes.Add (new Node (i));
			}
			for (int i = 0; i < links; i++) {
				int[] nums = lines [2 + i].Split (' ').Select (int.Parse).ToArray ();
				nodes [nums [0]].Neighbors.Add (nodes [nums [1]]);
				nodes [nums [1]].Neighbors.Add (nodes [nums [0]]);
				init += nums [0] + " " + nums [1] + "\n";
			}
			int start1 = int.Parse (lines [2 + links]);
			int start2 = int.Parse (lines [3 + links]);
			nodes [start1].Units [0] += 5;
			nodes [start1].Tolerance [0] = 4;
			nodes [start2].Units [1] += 5;
			nodes [start2].Tolerance [1] = 4;
		}

		private int round = 0;

		public void Tick ()
		{
			// user input
			List<List<string>> actions = new List<List<string>> ();
			for (int player = 0; player < 2; player++) {
				string state = "";
				if (round == 0) {
					state = init;
				}
				foreach (Node n in nodes)
					state += n.Print (player) + "\n";

				Console.WriteLine ("###Input " + player);
				Console.Write (state);
				Console.WriteLine ("###Output " + player + " 6");

				actions.Add (new List<string> ());
				for (int a = 0; a < 6; a++) {
					actions [player].Add (Console.ReadLine ());
				}
			}

			// place units
			for (int player = 0; player < 2; player++) {
				HashSet<int> toleranceReduced = new HashSet<int> ();
				for (int i = 0; i < 5; i++) {
					int n = int.Parse (actions [player] [i]);
					nodes [n].Units [player]++;
					if (!toleranceReduced.Contains (n)) {
						toleranceReduced.Add (n);
						nodes [n].Tolerance [player]--;
					}
				}
				if (actions [player] [5] != "NONE") {
					int n = int.Parse (actions [player] [5]);
					nodes [n].Units [player] -= 5;
					foreach (Node neighbor in nodes[n].Neighbors)
						neighbor.Units [player]++;
				}
			}

			// isolation deaths
			nodes.ForEach (n => n.UpdateOwner ());
			nodes.ForEach (n => n.KillIsolated ());

			round++;
		}

		public bool Play ()
		{
			return round < nodes.Count;
		}

		public void DeclareWinner ()
		{
			int p1 = nodes.Count (n => n.Units [0] > n.Units [1]);
			int p2 = nodes.Count (n => n.Units [0] < n.Units [1]);
			if (p1 < p2)
				Console.WriteLine ("###End 0 1");
			if (p1 == p2)
				Console.WriteLine ("###End 01");
			if (p1 > p2)
				Console.WriteLine ("###End 1 0");
		}
	}

	class Node
	{
		public int ID;
		public int[] Units = new int[2];
		public int[] Tolerance = new int[]{ 5, 5 };
		public bool[] Owner;
		public List<Node> Neighbors = new List<Node> ();

		public Node (int id)
		{
			this.ID = id;
		}

		public void UpdateOwner ()
		{
			Owner = new bool[] { Units [0] > Units [1], Units [0] < Units [1] };
		}

		public void KillIsolated ()
		{
			int neighborSum = 0;
			foreach (Node n in Neighbors) {
				if (n.Owner [0])
					neighborSum++;
				else if (n.Owner [1])
					neighborSum--;
			}
			if (Units [1] > 0 && neighborSum > 0)
				Units [1]--;
			if (Units [0] > 0 && neighborSum < 0)
				Units [0]--;
		}

		public string Print (int player)
		{
			int opponent = 1 - player;
			int canAssign = 0;
			if (Tolerance [player] > 0 && (Units [player] > 0 || Neighbors.Any (n => n.Units [player] > n.Units [opponent])))
				canAssign = 1;
			return string.Join (" ", new [] {
				Units [player],
				Tolerance [player],
				Units [opponent],
				Tolerance [opponent],
				canAssign
			});
		}
	}
}
